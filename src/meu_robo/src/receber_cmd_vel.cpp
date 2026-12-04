#include <algorithm>
#include <cmath>
#include <string>

#include "geometry_msgs/msg/twist.hpp"
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/float64.hpp"
#include <chrono>

// ---- medidas do robô (as mesmas do sim.yaml) ----
const double L = 0.18;            // distância do centro do robô até cada roda (m)
const double RAIO_RODA = 0.05;    // raio da roda (m)
const double RPM_MAX = 120.0;     // rpm do motor com duty 1.0
const double ANGULO_RODA[3] = {60.0, -60.0, 180.0};  // onde fica cada roda (graus)

// velocidade da borda da roda com duty 1.0, em m/s (cerca de 0,63 m/s)
const double V_MAX = RPM_MAX / 60.0 * 2.0 * M_PI * RAIO_RODA;

rclcpp::Node::SharedPtr no;
rclcpp::Publisher<std_msgs::msg::Float64>::SharedPtr motores[3];
rclcpp::Time ultima_msg;  // quando chegou o último /cmd_vel

void set_speed(int motor, double duty) {
    std_msgs::msg::Float64 msg;
    msg.data = duty;
    motores[motor]->publish(msg);
}

// o ROS chama esta função toda vez que chega uma mensagem no /cmd_vel
void chegou_cmd_vel(const geometry_msgs::msg::Twist & msg) {
    ultima_msg = no->now();
    double vx = msg.linear.x;   // para a frente (m/s)
    double vy = msg.linear.y;   // para a esquerda (m/s)
    double w = msg.angular.z;   // giro anti-horário (rad/s)

    // daqui para baixo é a mesma conta da lição 4
    double duty[3];
    for (int i = 0; i < 3; i++) {
        double a = ANGULO_RODA[i] * M_PI / 180.0;
        double v_roda = -std::sin(a) * vx + std::cos(a) * vy + L * w;
        duty[i] = v_roda / V_MAX;
    }

    double maior = std::max({std::fabs(duty[0]), std::fabs(duty[1]), std::fabs(duty[2])});
    if (maior > 1.0) {
        RCLCPP_WARN(no->get_logger(), "Rápido demais: reduzindo os três motores");
        for (int i = 0; i < 3; i++) duty[i] = duty[i] / maior;
    }

    RCLCPP_INFO(no->get_logger(), "vx = %.2f  vy = %.2f  w = %.2f  ->  duty: %.2f  %.2f  %.2f",
                vx, vy, w, duty[0], duty[1], duty[2]);

    // na lição 4 o mover() repetia o comando; aqui quem repete é quem publica no /cmd_vel
    for (int i = 0; i < 3; i++) set_speed(i, duty[i]);
}

void vigiar() {
    double passou = (no->now() - ultima_msg).seconds();
    if (passou > 0.5) {
        for (int i = 0; i < 3; i++) set_speed(i, 0.0);
    }
}

int main(int argc, char **argv) {
    rclcpp::init(argc, argv);
    no = rclcpp::Node::make_shared("receber_cmd_vel");

    for (int m = 0; m < 3; m++) {
        std::string topico = "/titan0/m_" + std::to_string(m) + "/cmd";
        motores[m] = no->create_publisher<std_msgs::msg::Float64>(topico, 10);
    }

    auto sub = no->create_subscription<geometry_msgs::msg::Twist>("/cmd_vel", 10, chegou_cmd_vel);
    
    ultima_msg = no->now();
    auto timer = no->create_wall_timer(std::chrono::milliseconds(100), vigiar);
    RCLCPP_INFO(no->get_logger(), "Esperando comandos no /cmd_vel...");
    rclcpp::spin(no);

    rclcpp::shutdown();
    return 0;
}
