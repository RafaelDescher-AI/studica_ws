#include <algorithm>
#include <cmath>
#include <string>

#include "geometry_msgs/msg/twist.hpp"
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/float64.hpp"

// NOVO: sem "const" e sem número. Os valores chegam do robo.yaml, lá no main
double L;
double RAIO_RODA;
double RPM_MAX;
double V_MAX;
const double ANGULO_RODA[3] = {60.0, -60.0, 180.0};

rclcpp::Node::SharedPtr no;
rclcpp::Publisher<std_msgs::msg::Float64>::SharedPtr motores[3];

void set_speed(int motor, double duty) {
    std_msgs::msg::Float64 msg;
    msg.data = duty;
    motores[motor]->publish(msg);
}

void chegou_cmd_vel(const geometry_msgs::msg::Twist & msg) {
    double vx = msg.linear.x;
    double vy = msg.linear.y;
    double w = msg.angular.z;

    double duty[3];

    for (int i = 0; i < 3; i++) {
        double a = ANGULO_RODA[i] * M_PI / 180;
        double v_roda = -std::sin(a) * vx + std::cos(a) * vy + L * w;
        duty[i] = v_roda / V_MAX;
    }

    double maior = std::max(
        {std::fabs(duty[0]), std::fabs(duty[1]), std::fabs(duty[2])}
    );

    if (maior > 1.0) {
        RCLCPP_WARN(no->get_logger(), "Rápido demais: reduzindo a velocidade dos três motores");
        for (int i = 0; i < 3; i++) {
            duty[i] /= maior;
        }
    }

    for (int i = 0; i < 3; i++) set_speed(i, duty[i]);
}

int main (int argc, char ** argv) {
    rclcpp::init(argc, argv);
    no = rclcpp::Node::make_shared("receber_cmd_vel");

    // NOVO: pegar as medidas que vieram do robo.yaml
    L = no->declare_parameter<double>("distancia_roda");
    RAIO_RODA = no->declare_parameter<double>("raio_roda");
    RPM_MAX = no->declare_parameter<double>("rpm_max");
    V_MAX = RPM_MAX / 60.0 * 2.0 * M_PI * RAIO_RODA;  // NOVO: a mesma conta, agora aqui

    RCLCPP_INFO(no->get_logger(), "Medidas: raio = %.3f m, L = %.3f m, rpm max = %.1f",  // NOVO
                RAIO_RODA, L, RPM_MAX);

    motores[0] = no->create_publisher<std_msgs::msg::Float64>("/titan0/m_0/cmd", 10);
    motores[1] = no->create_publisher<std_msgs::msg::Float64>("/titan0/m_1/cmd", 10);
    motores[2] = no->create_publisher<std_msgs::msg::Float64>("/titan0/m_2/cmd", 10);

    auto sub = no->create_subscription<geometry_msgs::msg::Twist>("/cmd_vel", 10, chegou_cmd_vel);

    RCLCPP_INFO(no->get_logger(), "Esperando comandos no /cmd_vel...");
    rclcpp::spin(no);

    rclcpp::shutdown();
    return 0;
}
