#include <chrono>
#include <cmath>
#include <thread>

#include "nav_msgs/msg/odometry.hpp"
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/float64.hpp"

// NOVO: os valores chegam do robo.yaml, lá no main
double L;
double RAIO_RODA;
double TICKS_POR_VOLTA;

double x = 1.792, y = 0.359, theta = M_PI / 2.0;

rclcpp::Node::SharedPtr no;
rclcpp::Publisher<std_msgs::msg::Float64>::SharedPtr pub_vel[3];  // NOVO: um por roda

double ticks[3];
double ticks_antes[3];
bool chegou[3] = {false, false, false};

void chegou_m0(const std_msgs::msg::Float64 & msg) { ticks[0] = msg.data; chegou[0] = true; }
void chegou_m1(const std_msgs::msg::Float64 & msg) { ticks[1] = msg.data; chegou[1] = true; }
void chegou_m2(const std_msgs::msg::Float64 & msg) { ticks[2] = msg.data; chegou[2] = true; }

int main(int argc, char ** argv) {
    rclcpp::init(argc, argv);
    no = rclcpp::Node::make_shared("odometria");

    // NOVO: pegar as medidas que vieram do robo.yaml
    L = no->declare_parameter<double>("distancia_roda");
    RAIO_RODA = no->declare_parameter<double>("raio_roda");
    TICKS_POR_VOLTA = no->declare_parameter<double>("ticks_por_volta");
    // ... daqui para baixo, igual ao que já estava

    auto sub0 = no->create_subscription<std_msgs::msg::Float64>("/titan0/m_0/encoder", 10, chegou_m0);
    auto sub1 = no->create_subscription<std_msgs::msg::Float64>("/titan0/m_1/encoder", 10, chegou_m1);
    auto sub2 = no->create_subscription<std_msgs::msg::Float64>("/titan0/m_2/encoder", 10, chegou_m2);
    auto pub = no->create_publisher<nav_msgs::msg::Odometry>("/odom", 10);

    pub_vel[0] = no->create_publisher<std_msgs::msg::Float64>("/roda_0/velocidade", 10);  // NOVO
    pub_vel[1] = no->create_publisher<std_msgs::msg::Float64>("/roda_1/velocidade", 10);  // NOVO
    pub_vel[2] = no->create_publisher<std_msgs::msg::Float64>("/roda_2/velocidade", 10);  // NOVO

    while (rclcpp::ok() && !(chegou[0] && chegou[1] && chegou[2])) {
        rclcpp::spin_some(no);
    }

    for (int i = 0; i < 3; i++) ticks_antes[i] = ticks[i];

    RCLCPP_INFO(no->get_logger(), "Encoders OK, calculando a odometria...");

    int contador = 0;
    while(rclcpp::ok()) {
        rclcpp::spin_some(no);

        double d[3];

        for (int i = 0; i < 3; i++) {
            double voltas = (ticks[i] - ticks_antes[i]) / TICKS_POR_VOLTA;
            d[i] = voltas * 2.0 * M_PI * RAIO_RODA;
            ticks_antes[i] = ticks[i];
        }

        // NOVO: velocidade de cada roda = quanto andou ÷ tempo do loop
        for (int i = 0; i < 3; i++) {
            std_msgs::msg::Float64 vel;
            vel.data = d[i] / 0.05;  // m/s
            pub_vel[i]->publish(vel);
        }

        double frente = (d[1] - d[0]) / std::sqrt(3.0);
        double lado = (d[0] + d[1] - 2.0 * d[2]) / 3.0;
        double giro = (d[0] + d[1] + d[2]) /(3.0 * L);

        x += frente * std::cos(theta) - lado * std::sin(theta);
        y += frente * std::sin(theta) + lado * std::cos(theta);
        theta += giro;

        nav_msgs::msg::Odometry odom;

        odom.header.stamp = no->now();
        odom.header.frame_id = "world";
        odom.child_frame_id = "base_link";
        odom.pose.pose.position.x = x;
        odom.pose.pose.position.y = y;
        odom.pose.pose.orientation.z = std::sin(theta / 2.0);
        odom.pose.pose.orientation.w = std::cos(theta / 2.0);
        odom.twist.twist.linear.x = frente / 0.05;  // NOVO: m/s para a frente
        odom.twist.twist.linear.y = lado / 0.05;    // NOVO: m/s para a esquerda
        odom.twist.twist.angular.z = giro / 0.05;   // NOVO: rad/s girando
        pub->publish(odom);

        contador++;
        if (contador % 10 == 0) {
            RCLCPP_INFO(no->get_logger(), "x: %.3f y %.3f theta: %.1f graus", x, y, theta * 180 / M_PI);
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }

    rclcpp::shutdown();
    return 0;
}
