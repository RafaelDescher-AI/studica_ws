#include <chrono>
#include <string>
#include <thread>

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/float64.hpp"

// um publisher para cada motor: motores[0], motores[1] e motores[2]
rclcpp::Publisher<std_msgs::msg::Float64>::SharedPtr motores[3];

// liga um motor (0, 1 ou 2) com a potência pedida (-1.0 a 1.0)
void set_speed(int motor, double duty) {
    std_msgs::msg::Float64 msg;
    msg.data = duty;
    motores[motor]->publish(msg);
}

// manda uma potência para cada motor, durante alguns segundos
void mover(double duty0, double duty1, double duty2, double segundos) {
    int vezes = segundos * 10;  // uma vez a cada 0,1 s
    for (int i = 0; i < vezes && rclcpp::ok(); i++) {
        set_speed(0, duty0);
        set_speed(1, duty1);
        set_speed(2, duty2);
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

// para os três motores (a Titan repete o último comando para sempre)
void parar() {
    if (rclcpp::ok()) {
        set_speed(0, 0.0);
        set_speed(1, 0.0);
        set_speed(2, 0.0);
    }
}

int main(int argc, char **argv) {
    rclcpp::init(argc, argv);
    auto no = rclcpp::Node::make_shared("tres_motores");

    // cria os três publishers: /titan0/m_0/cmd, /titan0/m_1/cmd e /titan0/m_2/cmd
    for (int m = 0; m < 3; m++) {
        std::string topico = "/titan0/m_" + std::to_string(m) + "/cmd";
        motores[m] = no->create_publisher<std_msgs::msg::Float64>(topico, 10);
    }

    RCLCPP_INFO(no->get_logger(), "Girando para a esquerda");
    mover(-0.5, 0.5, 0.0, 2.0);

    RCLCPP_INFO(no->get_logger(), "Girando para a direita");
    mover(0.5, -0.5, 0.0, 2.0);

    RCLCPP_INFO(no->get_logger(), "Parado");
    parar();

    rclcpp::shutdown();
    return 0;
}
