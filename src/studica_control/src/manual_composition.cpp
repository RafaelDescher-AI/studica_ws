/*
 * manual_composition.cpp — VERSÃO DE PC (simulador) do executável da Studica.
 *
 * No robô, o studica_launch.py roda o manual_composition real, que lê o
 * params.yaml e cria um nó para cada componente ligado (enabled: true),
 * falando com o hardware da VMX. Aqui ele lê o MESMO params.yaml e cria os
 * MESMOS nós, tópicos e serviços, mas o "hardware" é uma simulação 2D de um
 * robô de 3 rodas omni a 120° (kiwi drive) dentro de uma arena.
 *
 * Componentes simulados (os nomes vêm do params.yaml, como no robô real):
 *   titan       sub  /<titan>/m_N/cmd       std_msgs/Float64  duty -1.0 .. 1.0
 *               pub  /<titan>/m_N/encoder   std_msgs/Float64  contagem * dist_per_tick
 *               pub  /<titan>/m_N/rpm       std_msgs/Float64  rpm do eixo do motor
 *               srv  /<titan>/titan_cmd     studica_control/SetData
 *   ultrasonic  pub  /<nome>/range          sensor_msgs/Range  srv /<nome>/ultrasonic_cmd
 *   sharp       pub  /<nome>/range          sensor_msgs/Range  srv /<nome>/sharp_cmd
 *   imu         pub  /<topic>               sensor_msgs/Imu    srv /<nome>/get_imu_data
 * Os outros (cobra, servo, dio, encoder, parsec, colore, light_tower,
 * duty_cycle, gamepad) não são simulados: se estiverem enabled, aparece um aviso.
 *
 * Extras que SÓ existem no simulador (nunca use no código do robô), configurados
 * no sim.yaml:
 *   /sim/ground_truth  nav_msgs/Odometry     posição e velocidade REAIS, para comparar com a sua odometria
 *   /sim/pose          geometry_msgs/Pose2D  a mesma posição real, em formato curto
 *   /sim/markers       MarkerArray           arena, rastro, contorno real do robô
 *   /sim/reset         std_srvs/Trigger      volta o robô para a posição inicial
 *   /joint_states      giro das rodas, para o modelo URDF no RViz (sim.publish_joint_states)
 *   TF world->base_link (sim.publish_tf: true) ou world->odom fixo (false)
 *
 * Imperfeições copiadas do hardware de propósito:
 *   - A Titan repete o último /cmd para sempre (pare os motores antes de sair).
 *   - Zona morta: duty pequeno não move o motor.
 *   - Cada motor tem força um pouco diferente (sim.motor_strength).
 *   - O raio real das rodas é um pouco menor que o nominal (roletes amassam).
 *   - Os roletes das rodas omni escorregam um pouco, de forma aleatória.
 *   - Ao bater na parede o robô desliza ou para, mas os encoders continuam contando.
 *   - O giroscópio tem bias: o yaw do IMU deriva devagar.
 *   - Ultrassônico: cone largo, sem eco em paredes muito inclinadas, falhas ocasionais.
 *   - Sharp: lê longe demais abaixo de 10 cm.
 *
 * AVISO: a seção "física" (build_wheel_matrix e physics_step) contém a
 * cinemática do robô. Se você quer deduzir a cinemática sozinho, não leia
 * essas funções antes de tentar.
 */

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <deque>
#include <memory>
#include <string>
#include <vector>

#include "geometry_msgs/msg/pose2_d.hpp"
#include "geometry_msgs/msg/transform_stamped.hpp"
#include "nav_msgs/msg/odometry.hpp"
#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/joint_state.hpp"
#include "std_srvs/srv/trigger.hpp"
#include "tf2_ros/static_transform_broadcaster.h"
#include "tf2_ros/transform_broadcaster.h"
#include "visualization_msgs/msg/marker_array.hpp"
#include "sim/components.hpp"

using namespace std::chrono_literals;

namespace vmx_sim {

class OmniCore : public rclcpp::Node {
public:
    std::vector<std::shared_ptr<rclcpp::Node>> components;

    OmniCore() : Node("control_server") {
        RCLCPP_WARN(get_logger(), "*** manual_composition (PC): VMX SIMULADO, sem hardware real ***");
        read_sim_params();
        build_world();
        create_components();
        build_wheel_matrix();

        tf_ = std::make_unique<tf2_ros::TransformBroadcaster>(*this);
        static_tf_ = std::make_unique<tf2_ros::StaticTransformBroadcaster>(*this);
        if (!publish_tf_) publish_odom_frame();

        truth_pub_ = create_publisher<nav_msgs::msg::Odometry>("/sim/ground_truth", 10);
        pose_pub_ = create_publisher<geometry_msgs::msg::Pose2D>("/sim/pose", 10);
        marker_pub_ = create_publisher<visualization_msgs::msg::MarkerArray>("/sim/markers", 10);
        if (publish_joint_states_) {
            joint_pub_ = create_publisher<sensor_msgs::msg::JointState>("/joint_states", 10);
        }
        reset_srv_ = create_service<std_srvs::srv::Trigger>(
            "/sim/reset", [this](const std::shared_ptr<std_srvs::srv::Trigger::Request>,
                                 std::shared_ptr<std_srvs::srv::Trigger::Response> res) {
                reset_pose();
                res->success = true;
                res->message = "robo de volta na posicao inicial (motores e encoders nao mudaram)";
            });

        last_step_ = std::chrono::steady_clock::now();
        physics_timer_ = create_wall_timer(10ms, [this]() { physics_step(); });
        fast_timer_ = create_wall_timer(20ms, [this]() { publish_fast(); });
        viz_timer_ = create_wall_timer(100ms, [this]() { publish_visuals(); });
        RCLCPP_INFO(get_logger(), "arena %.1f x %.1f m, robo em x=%.2f y=%.2f yaw=%.0f graus",
                    arena_w_, arena_h_, robot_.x, robot_.y, rad2deg(robot_.yaw));
        if (!publish_tf_) {
            RCLCPP_INFO(get_logger(), "sim.publish_tf = false: publique voce mesmo odom -> base_link");
        }
    }

private:
    // ---------------- parâmetros ----------------
    template <typename T>
    T param(const std::string &name, const T &def) {
        if (!has_parameter(name)) declare_parameter<T>(name, def);
        return get_parameter(name).get_value<T>();
    }

    void read_sim_params() {
        arena_w_ = param("sim.arena_width", 3.0);
        arena_h_ = param("sim.arena_height", 2.0);
        obstacles_ = param("sim.obstacles", std::vector<double>{1.3, 1.4, 1.7, 2.0});
        // Só visual (RViz): cor de cada obstáculo e desenhos no chão.
        obstacle_colors_ = param("sim.obstacle_colors", std::vector<double>{});
        obstacle_heights_ = param("sim.obstacle_heights", std::vector<double>{});
        floor_lines_ = param("sim.floor_lines", std::vector<double>{});
        floor_circles_ = param("sim.floor_circles", std::vector<double>{});
        floor_rects_ = param("sim.floor_rects", std::vector<double>{});
        if (floor_rects_.size() % 5 != 0) {
            RCLCPP_ERROR(get_logger(), "sim.floor_rects precisa de grupos de 5 numeros: x, y, comprimento, largura, angulo_graus");
        }
        if (obstacle_colors_.size() % 3 != 0) {
            RCLCPP_ERROR(get_logger(), "sim.obstacle_colors precisa de grupos de 3 numeros: r, g, b (0 a 1)");
        }
        if (floor_lines_.size() % 4 != 0) {
            RCLCPP_ERROR(get_logger(), "sim.floor_lines precisa de grupos de 4 numeros: x0, y0, x1, y1");
        }
        if (floor_circles_.size() % 3 != 0) {
            RCLCPP_ERROR(get_logger(), "sim.floor_circles precisa de grupos de 3 numeros: x, y, raio");
        }
        start_ ={param("sim.start_x", 0.5), param("sim.start_y", 1.0), deg2rad(param("sim.start_yaw_deg", 0.0))};

        wheel_radius_ = param("sim.wheel_radius", 0.05);
        wheel_distance_ = param("sim.wheel_distance", 0.18);
        true_radius_scale_ = param("sim.true_wheel_radius_scale", 0.99);
        robot_radius_ = param("sim.robot_radius", 0.21);

        drive_titan_ = param("sim.drive_titan", std::string("titan0"));
        auto motors = param("sim.wheel_motors", std::vector<int64_t>{0, 1, 2});
        auto angles = param("sim.wheel_angles_deg", std::vector<double>{60.0, -60.0, 180.0});
        auto strength = param("sim.motor_strength", std::vector<double>{1.0, 0.97, 1.02});
        if (motors.size() != 3 || angles.size() != 3 || strength.size() != 3) {
            RCLCPP_FATAL(get_logger(), "sim.wheel_motors, sim.wheel_angles_deg e sim.motor_strength precisam de 3 valores");
            throw std::runtime_error("parametros de roda invalidos");
        }
        for (int i = 0; i < 3; i++) {
            wheels_[i].motor = static_cast<int>(motors[i]);
            wheels_[i].angle = deg2rad(angles[i]);
            wheels_[i].strength = strength[i];
            if (wheels_[i].motor < 0 || wheels_[i].motor > 3) {
                throw std::runtime_error("sim.wheel_motors: cada valor precisa ser 0..3");
            }
        }

        mp_.max_rpm = param("sim.motor_max_rpm", 120.0);
        mp_.tau = param("sim.motor_time_constant", 0.15);
        mp_.deadband = param("sim.motor_deadband", 0.05);
        mp_.encoder_cpr = param("sim.encoder_counts_per_rev", 1464.0);
        roller_slip_ = param("sim.roller_slip", 0.02);
        gyro_bias_ = deg2rad(param("sim.gyro_bias_deg_per_min", 1.0)) / 60.0;
        max_incidence_ = deg2rad(param("sim.ultrasonic_max_incidence_deg", 40.0));
        publish_tf_ = param("sim.publish_tf", true);
        publish_joint_states_ = param("sim.publish_joint_states", true);

        robot_.x = start_.x;
        robot_.y = start_.y;
        robot_.yaw = start_.yaw;
    }

    void build_world() {
        world_.add_box(0.0, 0.0, arena_w_, arena_h_);
        if (obstacles_.size() % 4 != 0) {
            RCLCPP_ERROR(get_logger(), "sim.obstacles precisa de grupos de 4 numeros: x_min, y_min, x_max, y_max");
        }
        for (size_t i = 0; i + 3 < obstacles_.size(); i += 4) {
            world_.add_box(obstacles_[i], obstacles_[i + 1], obstacles_[i + 2], obstacles_[i + 3]);
        }
    }

    // Posição do sensor no robô: sim.mount.<nome> = [x, y, yaw_graus].
    // Sem essa linha no sim.yaml: ultrassônico na frente, Sharp no lado direito.
    Mount mount_param(const std::string &sensor, RangeSim::Kind kind) {
        const std::vector<double> def = (kind == RangeSim::Kind::Ultrasonic)
                                            ? std::vector<double>{0.11, 0.0, 0.0}
                                            : std::vector<double>{0.0, -0.11, -90.0};
        auto v = param("sim.mount." + sensor, def);
        if (v.size() != 3) {
            RCLCPP_ERROR(get_logger(), "sim.mount.%s precisa de [x, y, yaw_graus]", sensor.c_str());
            v = def;
        }
        return {v[0], v[1], deg2rad(v[2])};
    }

    void create_components() {
        // ---- titan ----
        if (param("titan.enabled", true)) {
            for (const auto &s : param("titan.sensors", std::vector<std::string>{"titan0"})) {
                const std::string p = "titan." + s;
                const int rate = static_cast<int>(param(p + ".encoder_rate_hz", 20));
                std::array<MotorConfig, 4> cfgs;
                for (int i = 0; i < 4; i++) {
                    const std::string mp = p + ".m_" + std::to_string(i);
                    cfgs[i].absolute = param(mp + ".encoder_mode", std::string("quadrature")) == "absolute";
                    cfgs[i].dist_per_tick = param(mp + ".dist_per_tick", 1.0);
                    cfgs[i].invert_motor = param(mp + ".invert_motor", false);
                    cfgs[i].invert_encoder = param(mp + ".invert_encoder", false);
                    cfgs[i].invert_rpm = param(mp + ".invert_rpm", false);
                }
                auto t = std::make_shared<TitanSim>(s, cfgs, rate, mp_);
                if (s == drive_titan_) {
                    drive_ = t;
                    for (const auto &w : wheels_) t->motors[w.motor].strength = w.strength;
                }
                titans_.push_back(t);
                components.push_back(t);
            }
        }
        if (!drive_) {
            RCLCPP_ERROR(get_logger(), "nenhuma titan chamada '%s': o robo nao vai andar", drive_titan_.c_str());
        }

        // ---- sensores de distância ----
        auto add_ranges = [&](const std::string &group, RangeSim::Kind kind) {
            if (!param(group + ".enabled", true)) return;
            for (const auto &s : param(group + ".sensors", std::vector<std::string>{group})) {
                const auto frame = param(group + "." + s + ".frame_id", s + "_link");
                auto r = std::make_shared<RangeSim>(kind, s, frame, mount_param(s, kind), &world_, &robot_, max_incidence_);
                ranges_.push_back(r);
                components.push_back(r);
            }
        };
        add_ranges("ultrasonic", RangeSim::Kind::Ultrasonic);
        add_ranges("sharp", RangeSim::Kind::Sharp);

        // ---- componentes reais que o simulador não simula ----
        for (const char *c : {"cobra", "duty_cycle", "dio", "encoder", "light_tower", "gamepad", "servo",
                              "colore", "parsec"}) {
            if (param(std::string(c) + ".enabled", false)) {
                RCLCPP_WARN(get_logger(), "%s.enabled = true, mas o simulador nao simula '%s' (nenhum topico criado)", c, c);
            }
        }

        // ---- imu ----
        if (param("imu.enabled", true)) {
            imu_ = std::make_shared<ImuSim>(param("imu.name", std::string("imu")),
                                            param("imu.topic", std::string("imu")),
                                            param("imu.frame_id", std::string("imu_link")), gyro_bias_);
            components.push_back(imu_);
        }
    }

    // ---------------- física ----------------

    // Cada roda empurra o robô na direção tangente (sentido anti-horário) ao
    // círculo onde ela está montada. Para cada roda i:
    //   velocidade_da_roda_i = -sin(a_i) * vx + cos(a_i) * vy + L * w
    // O simulador precisa do caminho inverso (rodas -> movimento do robô),
    // então inverte essa matriz 3x3 uma vez, no início.
    void build_wheel_matrix() {
        double a[3][3];
        for (int i = 0; i < 3; i++) {
            a[i][0] = -std::sin(wheels_[i].angle);
            a[i][1] = std::cos(wheels_[i].angle);
            a[i][2] = wheel_distance_;
        }
        const double det = a[0][0] * (a[1][1] * a[2][2] - a[1][2] * a[2][1]) -
                           a[0][1] * (a[1][0] * a[2][2] - a[1][2] * a[2][0]) +
                           a[0][2] * (a[1][0] * a[2][1] - a[1][1] * a[2][0]);
        if (std::fabs(det) < 1e-9) {
            throw std::runtime_error("sim.wheel_angles_deg: com esses angulos o robo nao consegue se mover em todas as direcoes");
        }
        inv_[0][0] = (a[1][1] * a[2][2] - a[1][2] * a[2][1]) / det;
        inv_[0][1] = (a[0][2] * a[2][1] - a[0][1] * a[2][2]) / det;
        inv_[0][2] = (a[0][1] * a[1][2] - a[0][2] * a[1][1]) / det;
        inv_[1][0] = (a[1][2] * a[2][0] - a[1][0] * a[2][2]) / det;
        inv_[1][1] = (a[0][0] * a[2][2] - a[0][2] * a[2][0]) / det;
        inv_[1][2] = (a[0][2] * a[1][0] - a[0][0] * a[1][2]) / det;
        inv_[2][0] = (a[1][0] * a[2][1] - a[1][1] * a[2][0]) / det;
        inv_[2][1] = (a[0][1] * a[2][0] - a[0][0] * a[2][1]) / det;
        inv_[2][2] = (a[0][0] * a[1][1] - a[0][1] * a[1][0]) / det;
    }

    bool fits(double x, double y) const { return world_.distance_to_nearest_wall({x, y}) >= robot_radius_; }

    void physics_step() {
        const auto now = std::chrono::steady_clock::now();
        double dt = std::chrono::duration<double>(now - last_step_).count();
        last_step_ = now;
        dt = std::clamp(dt, 0.0, 0.05);
        if (dt <= 0.0) return;

        for (auto &t : titans_) t->step(dt);

        // velocidade na borda de cada roda (m/s), com o raio REAL e o escorregamento dos roletes
        double s[3] = {0.0, 0.0, 0.0};
        if (drive_) {
            for (int i = 0; i < 3; i++) {
                Wheel &w = wheels_[i];
                const double rpm = drive_->motors[w.motor].shaft_rpm;
                w.angle_pos += rpm / 60.0 * 2.0 * M_PI * dt;  // só para o desenho no RViz
                // escorregamento: ruído que muda devagar (constante de tempo 0.5 s)
                w.slip += -w.slip * dt / 0.5 + gauss(roller_slip_ * std::sqrt(2.0 * dt / 0.5));
                s[i] = rpm / 60.0 * 2.0 * M_PI * wheel_radius_ * true_radius_scale_ * (1.0 + w.slip);
            }
        }
        const double vx = inv_[0][0] * s[0] + inv_[0][1] * s[1] + inv_[0][2] * s[2];
        const double vy = inv_[1][0] * s[0] + inv_[1][1] * s[1] + inv_[1][2] * s[2];
        const double w = inv_[2][0] * s[0] + inv_[2][1] * s[1] + inv_[2][2] * s[2];

        // integra no referencial do mundo
        const double mid = robot_.yaw + w * dt / 2.0;
        const double dx = (vx * std::cos(mid) - vy * std::sin(mid)) * dt;
        const double dy = (vx * std::sin(mid) + vy * std::cos(mid)) * dt;
        const double old_x = robot_.x, old_y = robot_.y;

        // colisão: o corpo é um círculo. Na parede ele desliza ao longo dela,
        // ou para; as rodas patinam e os encoders continuam contando.
        const double gap = world_.distance_to_nearest_wall({robot_.x, robot_.y});
        auto ok = [&](double x, double y) {
            return fits(x, y) || world_.distance_to_nearest_wall({x, y}) > gap;  // deixa sair de dentro
        };
        bool bumped = false;
        if (ok(robot_.x + dx, robot_.y + dy)) {
            robot_.x += dx;
            robot_.y += dy;
        } else {
            bumped = true;
            if (ok(robot_.x + dx, robot_.y)) robot_.x += dx;
            else if (ok(robot_.x, robot_.y + dy)) robot_.y += dy;
        }
        robot_.yaw = wrap_angle(robot_.yaw + w * dt);
        if (bumped && (std::fabs(vx) > 0.01 || std::fabs(vy) > 0.01)) {
            RCLCPP_WARN_THROTTLE(get_logger(), *get_clock(), 2000,
                                 "BATIDA: o robo esta encostado na parede (rodas patinam, encoders continuam contando)");
        }
        robot_.bumped = bumped;

        // velocidade real (depois da colisão), no referencial do robô
        const double mx = (robot_.x - old_x) / dt, my = (robot_.y - old_y) / dt;
        const double bvx = mx * std::cos(mid) + my * std::sin(mid);
        const double bvy = -mx * std::sin(mid) + my * std::cos(mid);
        if (imu_) imu_->step(dt, w, (bvx - robot_.vx) / dt - w * bvy, (bvy - robot_.vy) / dt + w * bvx);
        robot_.vx = bvx;
        robot_.vy = bvy;
        robot_.w = w;
    }

    void reset_pose() {
        if (imu_) imu_->add_rotation(wrap_angle(start_.yaw - robot_.yaw));
        robot_.x = start_.x;
        robot_.y = start_.y;
        robot_.yaw = start_.yaw;
        robot_.bumped = false;
        trail_.clear();
        RCLCPP_INFO(get_logger(), "robo de volta na posicao inicial");
    }

    // ---------------- saída: TF, verdade, juntas, marcadores ----------------
    static geometry_msgs::msg::Quaternion yaw_to_q(double yaw) {
        geometry_msgs::msg::Quaternion q;
        q.z = std::sin(yaw / 2.0);
        q.w = std::cos(yaw / 2.0);
        return q;
    }

    // Com sim.publish_tf = false, quem publica odom -> base_link é a SUA
    // odometria. O simulador só diz onde fica "odom": na posição inicial.
    void publish_odom_frame() {
        geometry_msgs::msg::TransformStamped t;
        t.header.stamp = get_clock()->now();
        t.header.frame_id = "world";
        t.child_frame_id = "odom";
        t.transform.translation.x = start_.x;
        t.transform.translation.y = start_.y;
        t.transform.rotation = yaw_to_q(start_.yaw);
        static_tf_->sendTransform(t);
    }

    void publish_fast() {  // 50 Hz
        const auto stamp = get_clock()->now();

        nav_msgs::msg::Odometry truth;
        truth.header.stamp = stamp;
        truth.header.frame_id = "world";
        truth.child_frame_id = "base_link";
        truth.pose.pose.position.x = robot_.x;
        truth.pose.pose.position.y = robot_.y;
        truth.pose.pose.orientation = yaw_to_q(robot_.yaw);
        truth.twist.twist.linear.x = robot_.vx;
        truth.twist.twist.linear.y = robot_.vy;
        truth.twist.twist.angular.z = robot_.w;
        truth_pub_->publish(truth);

        if (publish_tf_) {
            geometry_msgs::msg::TransformStamped t;
            t.header.stamp = stamp;
            t.header.frame_id = "world";
            t.child_frame_id = "base_link";
            t.transform.translation.x = robot_.x;
            t.transform.translation.y = robot_.y;
            t.transform.rotation = yaw_to_q(robot_.yaw);
            tf_->sendTransform(t);
        }

        if (joint_pub_) {
            sensor_msgs::msg::JointState js;
            js.header.stamp = stamp;
            for (const auto &w : wheels_) {
                js.name.push_back("wheel_m" + std::to_string(w.motor) + "_joint");
                js.position.push_back(wrap_angle(w.angle_pos));
            }
            joint_pub_->publish(js);
        }
    }

    void publish_visuals() {  // 10 Hz
        geometry_msgs::msg::Pose2D pose;
        pose.x = robot_.x;
        pose.y = robot_.y;
        pose.theta = robot_.yaw;
        pose_pub_->publish(pose);

        if (trail_.empty() || std::hypot(trail_.back().x - robot_.x, trail_.back().y - robot_.y) > 0.01) {
            trail_.push_back({robot_.x, robot_.y});
            if (trail_.size() > 3000) trail_.pop_front();
        }

        using visualization_msgs::msg::Marker;
        visualization_msgs::msg::MarkerArray arr;
        const auto stamp = get_clock()->now();
        auto make = [&](const std::string &ns, int type) {
            Marker m;
            m.header.frame_id = "world";
            m.header.stamp = stamp;
            m.ns = ns;
            m.id = 0;
            m.type = type;
            m.action = Marker::ADD;
            m.pose.orientation.w = 1.0;
            m.color.a = 1.0;
            return m;
        };
        auto pt = [](double x, double y, double z) {
            geometry_msgs::msg::Point p;
            p.x = x; p.y = y; p.z = z;
            return p;
        };

        Marker floor = make("floor", Marker::CUBE);
        floor.pose.position = pt(arena_w_ / 2.0, arena_h_ / 2.0, -0.006);
        floor.scale.x = arena_w_; floor.scale.y = arena_h_; floor.scale.z = 0.01;
        floor.color.r = 0.85f; floor.color.g = 0.85f; floor.color.b = 0.82f;
        arr.markers.push_back(floor);

        // Desenhos no chão (só visual: o robô passa por cima e os sensores não veem)
        for (size_t i = 0; i + 2 < floor_circles_.size(); i += 3) {
            Marker c = make("floor_circles", Marker::CYLINDER);
            c.id = static_cast<int>(i / 3);
            c.pose.position = pt(floor_circles_[i], floor_circles_[i + 1], 0.0);
            c.scale.x = c.scale.y = 2.0 * floor_circles_[i + 2];
            c.scale.z = 0.001;
            c.color.r = 0.42f; c.color.g = 0.42f; c.color.b = 0.42f;
            arr.markers.push_back(c);
        }
        if (floor_lines_.size() >= 4) {
            Marker lines = make("floor_lines", Marker::LINE_LIST);
            lines.scale.x = 0.01;
            lines.color.r = 0.05f; lines.color.g = 0.05f; lines.color.b = 0.05f;
            for (size_t i = 0; i + 3 < floor_lines_.size(); i += 4) {
                lines.points.push_back(pt(floor_lines_[i], floor_lines_[i + 1], 0.002));
                lines.points.push_back(pt(floor_lines_[i + 2], floor_lines_[i + 3], 0.002));
            }
            arr.markers.push_back(lines);
        }
        // Retângulos chatos desenhados com 2 triângulos cada (um CUBE de 1 mm
        // girado nem sempre aparecia no RViz). Cantos em sentido anti-horário.
        if (floor_rects_.size() >= 5) {
            Marker rects = make("floor_rects", Marker::TRIANGLE_LIST);
            rects.scale.x = rects.scale.y = rects.scale.z = 1.0;
            rects.color.r = 0.05f; rects.color.g = 0.05f; rects.color.b = 0.05f;
            const double z = 0.0015;
            for (size_t i = 0; i + 4 < floor_rects_.size(); i += 5) {
                const double cx = floor_rects_[i], cy = floor_rects_[i + 1];
                const double hl = floor_rects_[i + 2] / 2.0, hw = floor_rects_[i + 3] / 2.0;
                const double a = deg2rad(floor_rects_[i + 4]);
                const double ux = std::cos(a), uy = std::sin(a);  // ao longo do comprimento
                const double vx = -uy, vy = ux;                    // ao longo da largura
                const auto p0 = pt(cx - ux * hl - vx * hw, cy - uy * hl - vy * hw, z);
                const auto p1 = pt(cx + ux * hl - vx * hw, cy + uy * hl - vy * hw, z);
                const auto p2 = pt(cx + ux * hl + vx * hw, cy + uy * hl + vy * hw, z);
                const auto p3 = pt(cx - ux * hl + vx * hw, cy - uy * hl + vy * hw, z);
                for (const auto &p : {p0, p1, p2, p0, p2, p3}) rects.points.push_back(p);
            }
            arr.markers.push_back(rects);
        }

        // Obstáculos preenchidos, na cor de sim.obstacle_colors (cinza se não tiver)
        for (size_t i = 0; i + 3 < obstacles_.size(); i += 4) {
            const size_t n = i / 4;
            Marker box = make("obstacles", Marker::CUBE);
            box.id = static_cast<int>(n);
            const double x0 = obstacles_[i], y0 = obstacles_[i + 1], x1 = obstacles_[i + 2], y1 = obstacles_[i + 3];
            const double h = n < obstacle_heights_.size() && obstacle_heights_[n] > 0.0 ? obstacle_heights_[n] : 0.05;
            box.pose.position = pt((x0 + x1) / 2.0, (y0 + y1) / 2.0, h / 2.0);
            box.scale.x = std::fabs(x1 - x0); box.scale.y = std::fabs(y1 - y0); box.scale.z = h;
            box.color.r = box.color.g = box.color.b = 0.6f;
            if (3 * n + 2 < obstacle_colors_.size()) {
                box.color.r = static_cast<float>(obstacle_colors_[3 * n]);
                box.color.g = static_cast<float>(obstacle_colors_[3 * n + 1]);
                box.color.b = static_cast<float>(obstacle_colors_[3 * n + 2]);
            }
            arr.markers.push_back(box);
        }

        // Paredes da arena grossas; contorno dos obstáculos fino, para a cor aparecer
        Marker walls = make("walls", Marker::LINE_LIST);
        walls.scale.x = 0.03;
        walls.color.r = 0.15f; walls.color.g = 0.15f; walls.color.b = 0.15f;
        Marker edges = make("obstacle_edges", Marker::LINE_LIST);
        edges.scale.x = 0.005;
        edges.color.r = 0.15f; edges.color.g = 0.15f; edges.color.b = 0.15f;
        for (size_t k = 0; k < world_.walls.size(); k++) {
            const auto &s = world_.walls[k];
            auto &m = (k < 4) ? walls : edges;  // as 4 primeiras são a arena (build_world)
            // depois da arena, cada obstáculo tem 4 segmentos: contorno logo acima do topo dele
            const size_t n = (k - 4) / 4;
            const double h = n < obstacle_heights_.size() && obstacle_heights_[n] > 0.0 ? obstacle_heights_[n] : 0.05;
            const double z = (k < 4) ? 0.03 : h + 0.001;
            m.points.push_back(pt(s.a.x, s.a.y, z));
            m.points.push_back(pt(s.b.x, s.b.y, z));
        }
        arr.markers.push_back(walls);
        if (!edges.points.empty()) arr.markers.push_back(edges);

        Marker trail = make("trail", Marker::LINE_STRIP);
        trail.scale.x = 0.01;
        trail.color.r = 0.95f; trail.color.g = 0.55f; trail.color.b = 0.1f;
        for (const auto &p : trail_) trail.points.push_back(pt(p.x, p.y, 0.002));
        if (trail.points.size() >= 2) arr.markers.push_back(trail);

        // contorno da posição REAL: círculo de colisão + seta da frente.
        // Verde = livre, vermelho = encostado na parede.
        Marker outline = make("true_pose", Marker::LINE_STRIP);
        outline.scale.x = 0.012;
        outline.color.r = robot_.bumped ? 0.9f : 0.1f;
        outline.color.g = robot_.bumped ? 0.15f : 0.75f;
        outline.color.b = robot_.bumped ? 0.15f : 0.25f;
        for (int k = 0; k <= 36; k++) {
            const double a = k * 2.0 * M_PI / 36.0;
            outline.points.push_back(pt(robot_.x + robot_radius_ * std::cos(a), robot_.y + robot_radius_ * std::sin(a), 0.004));
        }
        arr.markers.push_back(outline);

        Marker heading = make("true_heading", Marker::ARROW);
        heading.scale.x = 0.015; heading.scale.y = 0.04; heading.scale.z = 0.04;
        heading.color = outline.color;
        heading.points.push_back(pt(robot_.x + robot_radius_ * std::cos(robot_.yaw),
                                    robot_.y + robot_radius_ * std::sin(robot_.yaw), 0.004));
        heading.points.push_back(pt(robot_.x + (robot_radius_ + 0.08) * std::cos(robot_.yaw),
                                    robot_.y + (robot_radius_ + 0.08) * std::sin(robot_.yaw), 0.004));
        arr.markers.push_back(heading);

        Marker beams = make("beams", Marker::LINE_LIST);
        beams.scale.x = 0.012;
        // um valor por linha, sem espaços (o RViz desenha espaços muito largos em alguns PCs)
        std::string text = "x=" + fmt(robot_.x) + "m\ny=" + fmt(robot_.y) + "m\nyaw=" + fmt(rad2deg(robot_.yaw), 0) + "deg";
        for (const auto &r : ranges_) {
            const Vec2 o = r->origin();
            const double a = r->direction();
            const bool valid = !std::isinf(r->last_reading);
            const double len = valid ? r->last_reading : 0.15;
            std_msgs::msg::ColorRGBA c;
            c.r = valid ? 0.1f : 0.6f; c.g = valid ? 0.75f : 0.6f; c.b = valid ? 0.2f : 0.6f; c.a = 1.0f;
            beams.points.push_back(pt(o.x, o.y, 0.09));
            beams.points.push_back(pt(o.x + len * std::cos(a), o.y + len * std::sin(a), 0.09));
            beams.colors.push_back(c);
            beams.colors.push_back(c);
            text += std::string("\n") + r->get_name() + "=" + (valid ? fmt(r->last_reading) + "m" : "inf");
        }
        if (!beams.points.empty()) arr.markers.push_back(beams);

        Marker info = make("info", Marker::TEXT_VIEW_FACING);
        info.pose.position = pt(arena_w_ + 0.75, arena_h_ / 2.0, 0.1);
        info.scale.z = 0.1;
        info.color.r = info.color.g = info.color.b = 1.0f;
        info.text = text + (robot_.bumped ? "\nBATIDA!" : "");
        arr.markers.push_back(info);

        marker_pub_->publish(arr);
    }

    static std::string fmt(double v, int decimals = 2) {
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%.*f", decimals, v);
        return buf;
    }

    struct Pose { double x, y, yaw; };
    struct Wheel {
        int motor = 0;          // índice do motor na Titan
        double angle = 0.0;     // onde a roda está, em volta do centro (rad, 0 = frente)
        double strength = 1.0;  // < 1 = motor mais fraco
        double slip = 0.0;      // escorregamento atual dos roletes
        double angle_pos = 0.0; // ângulo da roda, para o desenho
    };

    // configuração
    double arena_w_ = 3.0, arena_h_ = 2.0;
    std::vector<double> obstacles_;
    std::vector<double> obstacle_colors_, obstacle_heights_, floor_lines_, floor_circles_, floor_rects_;  // só visual
    Pose start_{0.5, 1.0, 0.0};
    double wheel_radius_ = 0.05, wheel_distance_ = 0.18, true_radius_scale_ = 0.99, robot_radius_ = 0.21;
    std::array<Wheel, 3> wheels_;
    double inv_[3][3] = {};
    MotorParams mp_;
    std::string drive_titan_;
    double roller_slip_ = 0.02, gyro_bias_ = 0.0, max_incidence_ = 0.7;
    bool publish_tf_ = true, publish_joint_states_ = true;

    // estado
    World world_;
    Robot robot_;
    std::deque<Vec2> trail_;
    std::vector<std::shared_ptr<TitanSim>> titans_;
    std::shared_ptr<TitanSim> drive_;
    std::vector<std::shared_ptr<RangeSim>> ranges_;
    std::shared_ptr<ImuSim> imu_;
    std::chrono::steady_clock::time_point last_step_;

    // ros
    std::unique_ptr<tf2_ros::TransformBroadcaster> tf_;
    std::unique_ptr<tf2_ros::StaticTransformBroadcaster> static_tf_;
    rclcpp::Publisher<nav_msgs::msg::Odometry>::SharedPtr truth_pub_;
    rclcpp::Publisher<geometry_msgs::msg::Pose2D>::SharedPtr pose_pub_;
    rclcpp::Publisher<visualization_msgs::msg::MarkerArray>::SharedPtr marker_pub_;
    rclcpp::Publisher<sensor_msgs::msg::JointState>::SharedPtr joint_pub_;
    rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr reset_srv_;
    rclcpp::TimerBase::SharedPtr physics_timer_, fast_timer_, viz_timer_;
};

}  // namespace vmx_sim

int main(int argc, char *argv[]) {
    rclcpp::init(argc, argv);
    auto core = std::make_shared<vmx_sim::OmniCore>();
    rclcpp::executors::SingleThreadedExecutor exec;
    exec.add_node(core);
    for (auto &n : core->components) exec.add_node(n);
    exec.spin();
    rclcpp::shutdown();
    return 0;
}
