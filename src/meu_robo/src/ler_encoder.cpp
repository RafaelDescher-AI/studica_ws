#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/float64.hpp"

rclcpp::Node::SharedPtr no;
int contador = 0;
double ticks0 = 0.0;
double ticks1 = 0.0;
double ticks2 = 0.0;

void chegou_encoder0(const std_msgs::msg::Float64 & msg) {
    ticks0 = msg.data;
    
}
void chegou_encoder1(const std_msgs::msg::Float64 & msg) {
    ticks1 = msg.data;
}
void chegou_encoder2(const std_msgs::msg::Float64 & msg) {
    ticks2 = msg.data;
    
    contador +=1;
    if (contador % 10 == 0){
        RCLCPP_INFO(no->get_logger(), "ticks0: %.0f, ticks1: %.0f, ticks2: %.0f", ticks0, ticks1, ticks2);
    }
    
}    

int main(int argc, char **argv) {
    rclcpp::init(argc, argv);
    no = rclcpp::Node::make_shared("ler_encoder");

    auto sub_encoder0 = no->create_subscription<std_msgs::msg::Float64>("/titan0/m_0/encoder", 10, chegou_encoder0);

    auto sub_encoder1 = no->create_subscription<std_msgs::msg::Float64>("/titan0/m_1/encoder", 10, chegou_encoder1);

    auto sub_encoder2 = no->create_subscription<std_msgs::msg::Float64>("/titan0/m_2/encoder", 10, chegou_encoder2);
    // fica esperando mensagens e chamando as funções acima, até o Ctrl+C
    rclcpp::spin(no);

    rclcpp::shutdown();
    return 0;
}