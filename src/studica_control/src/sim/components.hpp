/*
 * components.hpp — the parts of the fake VMX shared by every simulator in
 * this package: the arena (World), the Titan motor controller, the range
 * sensors (ultrasonic, Sharp) and the IMU. Each one is a ROS 2 node with the
 * same name, topics, services and replies as Studica's real component.
 *
 * The simulators (vmx_sim.cpp = 2 wheels, omni_sim.cpp = 3 omni wheels) only
 * add the physics of their drive base and the RViz output.
 */
#pragma once

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <limits>
#include <memory>
#include <random>
#include <string>
#include <vector>

#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/imu.hpp"
#include "sensor_msgs/msg/range.hpp"
#include "std_msgs/msg/float64.hpp"
#include "studica_control/srv/set_data.hpp"

namespace vmx_sim {

using SetData = studica_control::srv::SetData;

constexpr double kInf = std::numeric_limits<double>::infinity();

inline double wrap_angle(double a) { return std::atan2(std::sin(a), std::cos(a)); }
inline double deg2rad(double d) { return d * M_PI / 180.0; }
inline double rad2deg(double r) { return r * 180.0 / M_PI; }

// ===========================================================================
// World: the arena walls and obstacles, as straight line segments.
// ===========================================================================

struct Vec2 { double x, y; };
struct Segment { Vec2 a, b; };

struct World {
    std::vector<Segment> walls;

    void add_box(double x0, double y0, double x1, double y1) {
        walls.push_back({{x0, y0}, {x1, y0}});
        walls.push_back({{x1, y0}, {x1, y1}});
        walls.push_back({{x1, y1}, {x0, y1}});
        walls.push_back({{x0, y1}, {x0, y0}});
    }

    // Casts a ray from `o` in direction `angle`. Returns false if nothing is hit
    // within max_dist. `incidence` is the angle between the ray and the wall's
    // normal: 0 = hitting the wall straight on, 90 deg = sliding along it.
    bool raycast(Vec2 o, double angle, double max_dist, double &dist, double &incidence) const {
        const Vec2 d{std::cos(angle), std::sin(angle)};
        bool hit = false;
        dist = max_dist;
        for (const auto &s : walls) {
            const Vec2 e{s.b.x - s.a.x, s.b.y - s.a.y};
            const double den = d.x * e.y - d.y * e.x;
            if (std::fabs(den) < 1e-12) continue;  // parallel
            const Vec2 w{s.a.x - o.x, s.a.y - o.y};
            const double t = (w.x * e.y - w.y * e.x) / den;  // distance along the ray
            const double u = (w.x * d.y - w.y * d.x) / den;  // 0..1 along the segment
            if (t >= 0.0 && t < dist && u >= 0.0 && u <= 1.0) {
                dist = t;
                hit = true;
                const double len = std::hypot(e.x, e.y);
                const double c = std::fabs(d.x * (-e.y) + d.y * e.x) / len;
                incidence = std::acos(std::clamp(c, 0.0, 1.0));
            }
        }
        return hit;
    }

    double distance_to_nearest_wall(Vec2 p) const {
        double best = kInf;
        for (const auto &s : walls) {
            const Vec2 e{s.b.x - s.a.x, s.b.y - s.a.y};
            const double len2 = e.x * e.x + e.y * e.y;
            double u = ((p.x - s.a.x) * e.x + (p.y - s.a.y) * e.y) / len2;
            u = std::clamp(u, 0.0, 1.0);
            best = std::min(best, std::hypot(p.x - (s.a.x + u * e.x), p.y - (s.a.y + u * e.y)));
        }
        return best;
    }
};

// ===========================================================================
// Shared simulation state
// ===========================================================================

struct Robot {
    double x = 0.0, y = 0.0, yaw = 0.0;  // true pose (world frame)
    double vx = 0.0, vy = 0.0;           // true speed in the robot frame (m/s): forward, left
    double w = 0.0;                      // true turn rate (rad/s), positive = counter-clockwise
    bool bumped = false;
};

struct MotorParams {
    double max_rpm = 120.0;      // shaft rpm at duty 1.0
    double tau = 0.15;           // seconds to reach ~63% of a new speed
    double deadband = 0.05;      // |duty| below this does not move the motor
    double encoder_cpr = 1464.0; // encoder counts per shaft revolution (sim value)
};

inline std::mt19937 &rng() {
    static std::mt19937 gen(std::random_device{}());
    return gen;
}
inline double gauss(double sigma) {
    if (sigma <= 0.0) return 0.0;
    std::normal_distribution<double> n(0.0, sigma);
    return n(rng());
}
inline double uniform01() {
    std::uniform_real_distribution<double> u(0.0, 1.0);
    return u(rng());
}

// ===========================================================================
// Titan: 4-motor controller. Same topics, service and replies as
// studica_control/src/components/titan_component.cpp.
// ===========================================================================

struct MotorConfig {
    bool absolute = false;  // encoder_mode: "absolute"
    double dist_per_tick = 1.0;
    bool invert_motor = false;
    bool invert_encoder = false;
    bool invert_rpm = false;
};

struct Motor {
    MotorConfig cfg;
    double duty = 0.0;        // last duty from /cmd or set_speed (kept forever, like the real Titan)
    double target_rpm = 0.0;  // used when pid_type != 0
    int pid_type = 0;         // 0 = open loop duty, 1/2 = closed-loop velocity
    bool motor_disabled = false;
    double strength = 1.0;    // < 1.0 = weaker motor (open loop only)
    double shaft_rpm = 0.0;   // true shaft speed
    double ticks = 0.0;       // true encoder ticks since last reset

    int64_t count() const {
        const int64_t c = static_cast<int64_t>(std::trunc(ticks));
        return cfg.invert_encoder ? -c : c;
    }
    double distance() const { return static_cast<double>(count()) * cfg.dist_per_tick; }
};

class TitanSim : public rclcpp::Node {
public:
    std::array<Motor, 4> motors;
    bool enabled = true;

    TitanSim(const std::string &name, const std::array<MotorConfig, 4> &cfgs,
             int encoder_rate_hz, const MotorParams &mp)
        : Node(name), mp_(mp) {
        for (int i = 0; i < 4; i++) motors[i].cfg = cfgs[i];

        service_ = create_service<SetData>(
            name + "/titan_cmd",
            [this](const std::shared_ptr<SetData::Request> req, std::shared_ptr<SetData::Response> res) {
                cmd(req, res);
            });

        for (int i = 0; i < 4; i++) {
            const std::string prefix = name + "/m_" + std::to_string(i);
            cmd_subs_[i] = create_subscription<std_msgs::msg::Float64>(
                prefix + "/cmd", 1, [this, i](std_msgs::msg::Float64::SharedPtr msg) {
                    if (!enabled) return;
                    motors[i].duty = msg->data;
                });
            rpm_pubs_[i] = create_publisher<std_msgs::msg::Float64>(prefix + "/rpm", 10);
            if (!motors[i].cfg.absolute) {
                encoder_pubs_[i] = create_publisher<std_msgs::msg::Float64>(prefix + "/encoder", 10);
                RCLCPP_INFO(get_logger(), "  m_%d: quadrature -> /%s/encoder, /%s/rpm", i, prefix.c_str(), prefix.c_str());
            } else {
                angle_pubs_[i] = create_publisher<std_msgs::msg::Float64>(prefix + "/angle", 10);
                RCLCPP_INFO(get_logger(), "  m_%d: absolute   -> /%s/angle, /%s/rpm", i, prefix.c_str(), prefix.c_str());
            }
        }

        timer_ = create_wall_timer(std::chrono::milliseconds(1000 / std::max(1, encoder_rate_hz)),
                                   [this]() { publish_feedback(); });
        RCLCPP_INFO(get_logger(), "titan ready (SIMULATED)");
    }

    // Advances the motor model by dt seconds.
    void step(double dt) {
        for (auto &m : motors) {
            double target = 0.0;
            if (enabled && !m.motor_disabled) {
                const double sign = m.cfg.invert_motor ? -1.0 : 1.0;
                if (m.pid_type == 0) {
                    const double d = std::clamp(m.duty, -1.0, 1.0);
                    const double mag = std::fabs(d) <= mp_.deadband ? 0.0
                                       : (std::fabs(d) - mp_.deadband) / (1.0 - mp_.deadband);
                    target = sign * std::copysign(mag, d) * mp_.max_rpm * m.strength;
                } else {
                    // closed loop: the Titan's own PID compensates for friction and weak motors
                    target = sign * std::clamp(m.target_rpm, -mp_.max_rpm, mp_.max_rpm);
                }
            }
            const double tau = (m.pid_type == 0) ? mp_.tau : mp_.tau * 0.6;
            m.shaft_rpm += (target - m.shaft_rpm) * std::min(1.0, dt / tau);
            if (std::fabs(m.shaft_rpm) < 1e-4) m.shaft_rpm = 0.0;
            m.ticks += m.shaft_rpm / 60.0 * mp_.encoder_cpr * dt;
        }
    }

private:
    void publish_feedback() {
        if (!enabled) return;
        for (int i = 0; i < 4; i++) {
            const Motor &m = motors[i];
            std_msgs::msg::Float64 msg;
            if (!m.cfg.absolute) {
                msg.data = m.distance();
                encoder_pubs_[i]->publish(msg);
            } else {
                double deg = std::fmod(m.ticks / mp_.encoder_cpr * 360.0, 360.0);
                if (deg < 0) deg += 360.0;
                msg.data = m.cfg.invert_encoder ? std::fmod(360.0 - deg, 360.0) : deg;
                angle_pubs_[i]->publish(msg);
            }
            msg.data = rpm_reading(m);
            rpm_pubs_[i]->publish(msg);
        }
    }

    static double rpm_reading(const Motor &m) {
        double r = m.shaft_rpm;
        if (std::fabs(r) > 0.5) r += gauss(0.4);  // a real rpm reading is never perfectly steady
        return m.cfg.invert_rpm ? -r : r;
    }

    void cmd(const std::shared_ptr<SetData::Request> request, std::shared_ptr<SetData::Response> response) {
        const std::string &params = request->params;
        const int motor = request->initparams.n_encoder;
        const auto ms = std::to_string(motor);

        auto ok = [&](const std::string &msg) { response->success = true; response->message = msg; };
        auto fail = [&](const std::string &msg) { response->success = false; response->message = msg; };

        static const std::vector<std::string> per_motor = {
            "set_speed", "stop", "disable_motor", "set_target_velocity", "autotune_motor",
            "set_motor_pid_type", "setup_encoder", "configure_encoder", "set_encoder_resolution",
            "reset_encoder", "set_current_limit", "set_current_limit_mode", "invert_motor",
            "invert_motor_direction", "invert_motor_rpm", "invert_encoder_direction", "get_rpm",
            "get_encoder_count", "get_encoder_distance", "get_cypher_angle", "set_sensitivity"};
        if (std::find(per_motor.begin(), per_motor.end(), params) != per_motor.end() &&
            (motor < 0 || motor > 3)) {
            fail("motor " + ms + " does not exist (initparams.n_encoder must be 0..3)");
            return;
        }
        Motor *m = (motor >= 0 && motor <= 3) ? &motors[motor] : nullptr;

        // --- basic control ---
        if (params == "enable") {
            enabled = true;
            ok("titan enabled");
        } else if (params == "disable") {
            for (auto &mm : motors) { mm.duty = 0.0; mm.target_rpm = 0.0; }
            enabled = false;
            ok("titan disabled");
        } else if (params == "set_speed") {
            if (m->pid_type != 0) {
                fail("motor " + ms + " is in pid type " + std::to_string(m->pid_type) +
                     "; switch to pid type 0 before open-loop duty commands");
            } else {
                m->duty = request->initparams.speed;
                m->motor_disabled = false;
                ok("motor " + ms + " speed set to " + std::to_string(request->initparams.speed));
            }
        } else if (params == "set_speed_all") {
            for (int i = 0; i < 4; i++) {
                if (motors[i].pid_type != 0) {
                    fail("motor " + std::to_string(i) + " is in pid type " + std::to_string(motors[i].pid_type) +
                         "; switch to pid type 0 before open-loop duty commands");
                    return;
                }
            }
            for (auto &mm : motors) mm.duty = request->initparams.speed;
            ok("all motors set to " + std::to_string(request->initparams.speed));
        } else if (params == "stop") {
            if (m->pid_type == 0) m->duty = 0.0; else m->target_rpm = 0.0;
            ok("motor " + ms + " stopped");
        } else if (params == "disable_motor") {
            m->duty = 0.0;
            m->target_rpm = 0.0;
            m->motor_disabled = true;
            ok("motor " + ms + " disabled");
        } else if (params == "set_motor_stop_mode") {
            ok("stop mode set to " + std::to_string(request->initparams.int_value));

        // --- closed loop velocity ---
        } else if (params == "set_target_velocity") {
            if (m->pid_type == 0) {
                fail("motor " + ms + " is in pid type 0 (OFF); set pid type 1 or 2 before set_target_velocity");
            } else {
                m->target_rpm = request->initparams.speed;
                m->motor_disabled = false;
                ok("motor " + ms + " target velocity set to " + std::to_string(request->initparams.speed) + " rpm");
            }

        // --- pid tuning ---
        } else if (params == "set_pid_type") {
            const int type = request->initparams.int_value;
            for (auto &mm : motors) {
                mm.pid_type = type;
                if (type == 0) mm.target_rpm = 0.0;
            }
            ok("pid type set to " + std::to_string(type));
        } else if (params == "set_motor_pid_type") {
            const int type = request->initparams.int_value;
            m->pid_type = type;
            if (type == 0) m->target_rpm = 0.0;
            ok("motor " + ms + " pid type set to " + std::to_string(type));
        } else if (params == "set_sensitivity") {
            ok("motor " + ms + " sensitivity set to " + std::to_string(request->initparams.int_value));
        } else if (params == "autotune") {
            ok("autotune started on all motors");  // the simulated PID is always tuned
        } else if (params == "autotune_motor") {
            ok("autotune started on motor " + ms);

        // --- encoder configuration ---
        } else if (params == "setup_encoder") {
            ok("encoder " + ms + " setup complete");
        } else if (params == "configure_encoder") {
            m->cfg.dist_per_tick = request->initparams.dist_per_tick;
            ok("encoder " + ms + " configured");
        } else if (params == "set_encoder_resolution") {
            ok("encoder " + ms + " resolution set to " + std::to_string(request->initparams.int_value) + " cpr");
        } else if (params == "reset_encoder") {
            m->ticks = 0.0;
            ok("encoder " + ms + " reset");

        // --- current limiting (accepted, no effect in the sim) ---
        } else if (params == "set_current_limit") {
            ok("motor " + ms + " current limit set to " + std::to_string(request->initparams.speed) + " amps");
        } else if (params == "set_current_limit_mode") {
            ok("motor " + ms + " current limit mode set to " + std::to_string(request->initparams.int_value));

        // --- direction / inversion (the sim sets the flag to true) ---
        } else if (params == "invert_motor") {
            m->cfg.invert_motor = true;
            ok("motor " + ms + " direction inverted");
        } else if (params == "invert_motor_direction") {
            m->cfg.invert_motor = true;
            ok("motor " + ms + " hardware direction inverted");
        } else if (params == "invert_motor_rpm") {
            m->cfg.invert_rpm = true;
            ok("motor " + ms + " rpm sign inverted");
        } else if (params == "invert_encoder_direction") {
            m->cfg.invert_encoder = true;
            ok("motor " + ms + " encoder direction inverted");

        // --- read back ---
        } else if (params == "get_rpm") {
            ok(std::to_string(rpm_reading(*m)));
        } else if (params == "get_encoder_count") {
            ok(std::to_string(m->count()));
        } else if (params == "get_encoder_distance") {
            ok(std::to_string(m->distance()));
        } else if (params == "get_target_rpm") {
            ok(std::to_string(motors[0].target_rpm) + "," + std::to_string(motors[1].target_rpm) + "," +
               std::to_string(motors[2].target_rpm) + "," + std::to_string(motors[3].target_rpm));
        } else if (params == "get_cypher_angle") {
            double deg = std::fmod(m->ticks / mp_.encoder_cpr * 360.0, 360.0);
            ok(std::to_string(deg < 0 ? deg + 360.0 : deg));

        // --- real Titan commands that this sim does not model ---
        } else if (params == "set_target_distance" || params == "set_target_angle" ||
                   params == "set_position_hold" || params == "set_angle_limits" ||
                   params == "get_limit_switch" || params == "get_controller_temp" ||
                   params == "get_firmware_version" || params == "get_hardware_version" ||
                   params == "get_serial_number") {
            fail("'" + params + "' is a real Titan command, but the simulator does not simulate it");
        } else {
            fail("unknown command '" + params + "'");
        }
    }

    MotorParams mp_;
    std::array<rclcpp::Subscription<std_msgs::msg::Float64>::SharedPtr, 4> cmd_subs_;
    std::array<rclcpp::Publisher<std_msgs::msg::Float64>::SharedPtr, 4> rpm_pubs_, encoder_pubs_, angle_pubs_;
    rclcpp::Service<SetData>::SharedPtr service_;
    rclcpp::TimerBase::SharedPtr timer_;
};

// ===========================================================================
// Range sensors: ultrasonic (HC-SR04) and Sharp IR (GP2Y). Same topic,
// message fields and service as ultrasonic_component.cpp / sharp_component.cpp.
// ===========================================================================

struct Mount { double x = 0.0, y = 0.0, yaw = 0.0; };  // relative to the robot centre (m, m, rad)

class RangeSim : public rclcpp::Node {
public:
    enum class Kind { Ultrasonic, Sharp };

    Mount mount;
    double last_reading = kInf;  // last published value, for drawing

    RangeSim(Kind kind, const std::string &name, const std::string &frame_id, const Mount &mnt,
             const World *world, const Robot *robot, double max_incidence)
        : Node(name), mount(mnt), kind_(kind), frame_id_(frame_id), world_(world), robot_(robot),
          max_incidence_(max_incidence) {
        const std::string srv = (kind == Kind::Ultrasonic) ? "/ultrasonic_cmd" : "/sharp_cmd";
        service_ = create_service<SetData>(
            name + srv,
            [this](const std::shared_ptr<SetData::Request> req, std::shared_ptr<SetData::Response> res) {
                cmd(req->params, res);
            });
        publisher_ = create_publisher<sensor_msgs::msg::Range>(name + "/range", 10);
        timer_ = create_wall_timer(std::chrono::milliseconds(50), [this]() { publish_range(); });
        RCLCPP_INFO(get_logger(), "%s ready (SIMULATED) -> /%s/range",
                    kind == Kind::Ultrasonic ? "ultrasonic" : "sharp", name.c_str());
    }

    Vec2 origin() const {
        const double c = std::cos(robot_->yaw), s = std::sin(robot_->yaw);
        return {robot_->x + c * mount.x - s * mount.y, robot_->y + s * mount.x + c * mount.y};
    }
    double direction() const { return robot_->yaw + mount.yaw; }

private:
    // What the raw sensor would measure right now, in metres (before the
    // component turns out-of-range values into inf). Returns 0 for "no echo".
    double raw_measurement() const {
        const Vec2 o = origin();
        double d = 0.0, inc = 0.0;
        if (kind_ == Kind::Ultrasonic) {
            // The sound cone is ~15 deg wide: the nearest surface anywhere inside it answers.
            double best = kInf;
            for (int k = -2; k <= 2; k++) {
                const double a = direction() + k * (kFov / 4.0);
                if (world_->raycast(o, a, 6.0, d, inc) && inc < max_incidence_) best = std::min(best, d);
            }
            if (std::isinf(best)) return 0.0;        // sound bounced away: no echo
            if (uniform01() < 0.01) return 0.0;      // occasional missed echo
            return std::max(0.0, best + gauss(0.004));
        }
        // Sharp IR: a narrow beam
        if (!world_->raycast(o, direction(), 2.0, d, inc)) return 2.0;
        if (d < 0.10) d = 0.10 + (0.10 - d) * 2.5;  // too close: the output curve folds back
        return std::max(0.0, d * (1.0 + gauss(0.015)));
    }

    void publish_range() {
        const double min_range = (kind_ == Kind::Ultrasonic) ? 0.02 : 0.1;
        const double max_range = (kind_ == Kind::Ultrasonic) ? 4.0 : 0.8;

        double distance = raw_measurement();
        if (distance < min_range || distance > max_range) distance = kInf;

        sensor_msgs::msg::Range msg;
        msg.header.stamp = get_clock()->now();
        msg.header.frame_id = frame_id_;
        msg.radiation_type = (kind_ == Kind::Ultrasonic) ? sensor_msgs::msg::Range::ULTRASOUND
                                                          : sensor_msgs::msg::Range::INFRARED;
        msg.field_of_view = kFov;
        msg.min_range = min_range;
        msg.max_range = max_range;
        msg.range = static_cast<float>(distance);
        publisher_->publish(msg);
        last_reading = distance;
    }

    void cmd(const std::string &params, std::shared_ptr<SetData::Response> response) {
        const double m = raw_measurement();
        if (kind_ == Kind::Ultrasonic) {
            if (params == "get_distance" || params == "get_distance_millimeters") {
                response->success = true;
                response->message = std::to_string(m * 1000.0);
                return;
            }
            if (params == "get_distance_inches") {
                response->success = true;
                response->message = std::to_string(m * 1000.0 / 25.4);
                return;
            }
        } else if (params == "get_distance") {
            response->success = true;
            response->message = std::to_string(m * 100.0);  // centimetres
            return;
        }
        response->success = false;
        response->message = "unknown command '" + params + "'";
    }

    static constexpr double kFov = 0.26;  // radians, same as the real components
    Kind kind_;
    std::string frame_id_;
    const World *world_;
    const Robot *robot_;
    double max_incidence_;
    rclcpp::Publisher<sensor_msgs::msg::Range>::SharedPtr publisher_;
    rclcpp::Service<SetData>::SharedPtr service_;
    rclcpp::TimerBase::SharedPtr timer_;
};

// ===========================================================================
// IMU (navX). Same topic, message layout and service as imu_component.cpp.
// ===========================================================================

class ImuSim : public rclcpp::Node {
public:
    ImuSim(const std::string &name, const std::string &topic, const std::string &frame_id, double gyro_bias)
        : Node(name), frame_id_(frame_id), gyro_bias_(gyro_bias) {
        service_ = create_service<SetData>(
            name + "/get_imu_data",
            [this](const std::shared_ptr<SetData::Request> req, std::shared_ptr<SetData::Response> res) {
                if (req->params == "zero_yaw") {
                    yaw_offset_ = yaw_est_;
                    res->success = true;
                    res->message = "yaw zeroed";
                    RCLCPP_INFO(get_logger(), "yaw zeroed");
                } else {
                    // the navX reports Euler yaw in degrees, clockwise-positive (opposite sign to the topic)
                    res->success = true;
                    res->message = "pitch: " + std::to_string(0.0f) + ", yaw: " +
                                   std::to_string(static_cast<float>(-rad2deg(yaw()))) + ", roll: " +
                                   std::to_string(0.0f);
                }
            });
        publisher_ = create_publisher<sensor_msgs::msg::Imu>(topic, 10);
        timer_ = create_wall_timer(std::chrono::milliseconds(50), [this]() { publish_data(); });
        RCLCPP_INFO(get_logger(), "imu component ready (SIMULATED) -> %s", topic.c_str());
    }

    // Called by the physics loop with the true motion.
    void step(double dt, double true_w, double accel_x, double accel_y) {
        gyro_z_ = true_w + gyro_bias_ + gauss(0.002);
        yaw_est_ += gyro_z_ * dt;  // like a real IMU, yaw is integrated from the gyro, so it drifts
        accel_x_ = accel_x + gauss(0.05);
        accel_y_ = accel_y + gauss(0.05);
    }
    // The robot was picked up and put down rotated by `delta` (the gyro sees the rotation).
    void add_rotation(double delta) { yaw_est_ += delta; }

private:
    double yaw() const { return wrap_angle(yaw_est_ - yaw_offset_); }

    void publish_data() {
        sensor_msgs::msg::Imu msg;
        msg.header.stamp = get_clock()->now();
        msg.header.frame_id = frame_id_;
        const double y = yaw();
        msg.orientation.x = 0.0;
        msg.orientation.y = 0.0;
        msg.orientation.z = std::sin(y / 2.0);
        msg.orientation.w = std::cos(y / 2.0);
        msg.angular_velocity.x = gauss(0.002);
        msg.angular_velocity.y = gauss(0.002);
        msg.angular_velocity.z = gyro_z_;
        msg.linear_acceleration.x = accel_x_;
        msg.linear_acceleration.y = accel_y_;
        msg.linear_acceleration.z = 9.80665 + gauss(0.05);
        msg.orientation_covariance[0] = -1.0;
        msg.angular_velocity_covariance[0] = -1.0;
        msg.linear_acceleration_covariance[0] = -1.0;
        publisher_->publish(msg);
    }

    std::string frame_id_;
    double gyro_bias_;
    double yaw_est_ = 0.0, yaw_offset_ = 0.0;  // starts zeroed, like the real component
    double gyro_z_ = 0.0, accel_x_ = 0.0, accel_y_ = 0.0;
    rclcpp::Publisher<sensor_msgs::msg::Imu>::SharedPtr publisher_;
    rclcpp::Service<SetData>::SharedPtr service_;
    rclcpp::TimerBase::SharedPtr timer_;
};

}  // namespace vmx_sim
