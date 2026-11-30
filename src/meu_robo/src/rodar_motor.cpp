#include <chrono>
#include <thread>

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/float64.hpp"

rclcpp::Publisher<std_msgs::msg::Float64>::SharedPtr motor2;
rclcpp::Publisher<std_msgs::msg::Float64>::SharedPtr motor0;

// liga o motor 0 com a potência pedida (-1.0 a 1.0)
void set_speed(double duty) {
    std_msgs::msg::Float64 msg;
    msg.data = duty;
    motor2->publish(msg);
    motor0->publish(msg);
}

int main(int argc, char **argv) {
    rclcpp::init(argc, argv);
    auto no = rclcpp::Node::make_shared("rodar_motor");
    motor2 = no->create_publisher<std_msgs::msg::Float64>("/titan0/m_2/cmd", 10);
    motor0 = no->create_publisher<std_msgs::msg::Float64>("/titan0/m_0/cmd", 10);

  RCLCPP_INFO(no->get_logger(), "Motor ligado");

    // potência 1.0 por 5 segundos: manda 50 vezes, uma a cada 0,1 s
    for (int i = 0; i < 50 && rclcpp::ok(); i++) {
        set_speed(1);
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    RCLCPP_INFO(no->get_logger(), "Motor desligado");

    // para o motor (a Titan repete o último comando para sempre)
    if (rclcpp::ok()) set_speed(0.0);

    rclcpp::shutdown();
    return 0;
}