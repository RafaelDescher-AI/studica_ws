#include <chrono>
#include <cmath>
#include <thread>

#include "geometry_msgs/msg/twist.hpp"
#include "nav_msgs/msg/odometry.hpp"
#include "rclcpp/rclcpp.hpp"

const double DISTANCIA = 1.0;   // m
const double VELOCIDADE = 0.2;  // m/s

// o que a odometria disse por último
double x = 0.0;
double y = 0.0;
bool recebeu = false;

void chegou_odom(const nav_msgs::msg::Odometry & msg) {
    x = msg.pose.pose.position.x;
    y = msg.pose.pose.position.y;
    recebeu = true;
}

int main(int argc, char ** argv) {
    rclcpp::init(argc, argv);
    auto no = rclcpp::Node::make_shared("andar_1m");
    auto sub = no->create_subscription<nav_msgs::msg::Odometry>("/odom", 10, chegou_odom);
    auto pub = no->create_publisher<geometry_msgs::msg::Twist>("/cmd_vel", 10);

    // 1. espera a primeira posição da odometria (igual ao "recebeu" das 3 voltas)
    while (rclcpp::ok() && !recebeu) {
        rclcpp::spin_some(no);
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    // 2. guarda onde o robô começou, uma vez só
    double x_comeco = x;
    double y_comeco = y;
    RCLCPP_INFO(no->get_logger(), "Comecei em x=%.3f y=%.3f", x_comeco, y_comeco);

    // 3. anda até a odometria dizer que andou 1 m
    double andou = 0.0;
    while (rclcpp::ok() && andou < DISTANCIA) {
        geometry_msgs::msg::Twist cmd;
        cmd.linear.x = VELOCIDADE;  // para a frente
        pub->publish(cmd);          // toda volta, senão o vigia para o robô

        rclcpp::spin_some(no);      // atualiza o x e o y
        andou = std::sqrt((x - x_comeco) * (x - x_comeco) + (y - y_comeco) * (y - y_comeco));
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }

    // 4. para (um Twist novo vem com tudo em zero)
    if (rclcpp::ok()) pub->publish(geometry_msgs::msg::Twist());
    RCLCPP_INFO(no->get_logger(), "Parei: a odometria diz que andei %.3f m", andou);

    rclcpp::shutdown();
    return 0;
}