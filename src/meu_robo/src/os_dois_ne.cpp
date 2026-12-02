#include <chrono>
#include <thread>

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/float64.hpp"

rclcpp::Node::SharedPtr no;
rclcpp::Publisher<std_msgs::msg::Float64>::SharedPtr motor0;
int contador = 0;
double ticks0 = 0.0;
double voltas = 0.0;

bool recebeu = false;       
double voltas_maxima = 0.0;

void set_speed(double duty) {
    std_msgs::msg::Float64 msg;
    msg.data = duty;
    motor0->publish(msg);
}

void chegou_encoder0(const std_msgs::msg::Float64 & msg) {
    ticks0 = msg.data;
    voltas = ticks0 / 1464.0;
    contador +=1;
    recebeu = true;
    if (contador % 10 == 0){
        RCLCPP_INFO(no->get_logger(), "ticks0 %.0f, voltas: %.2f", ticks0, voltas);
    }
    
}

int main(int argc, char **argv) {
    
    rclcpp::init(argc, argv);
    no = rclcpp::Node::make_shared("tres_voltas");
    
    motor0 = no->create_publisher<std_msgs::msg::Float64>("/titan0/m_0/cmd", 10);
    auto sub_encoder0 = no->create_subscription<std_msgs::msg::Float64>("/titan0/m_0/encoder", 10, chegou_encoder0);

    
    
    while (rclcpp::ok() && !recebeu) {
        rclcpp::spin_some(no);
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    voltas_maxima = voltas + 3;
    
    while (rclcpp::ok() && voltas < voltas_maxima) {
        set_speed(1);
        rclcpp::spin_some(no);
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    if (rclcpp::ok()) set_speed(0.0);
    rclcpp::shutdown();
    return 0;
}