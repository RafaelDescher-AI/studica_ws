#include <chrono>
#include <cmath>
#include <thread>

#include "nav_msgs/msg/odometry.hpp"
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/float64.hpp"
#include "sensor_msgs/msg/imu.hpp"

// ---- medidas do robô (as mesmas do sim.yaml) ----
const double L = 0.18;              // distância do centro do robô até cada roda (m)
const double RAIO_RODA = 0.05;      // raio da roda (m)
const double TICKS_POR_VOLTA = 1464.0;
double heading = 0;
double heading_comeco = 0;

// ---- onde o robô começa (centro da área de partida, igual ao sim.yaml) ----
double x = 1.792;           // m
double y = 0.359;           // m
double theta = M_PI / 2.0;  // rad (90° = virado para cima no RViz)

rclcpp::Node::SharedPtr no;

double ticks[3];                        // última leitura de cada encoder
double ticks_antes[3];                  // leitura da volta anterior do loop
bool chegou[3] = {false, false, false}; // já chegou alguma leitura deste encoder?


void chegou_imu(const sensor_msgs::msg::Imu & msg) {
    heading = 2 * std::atan2(msg.orientation.z, msg.orientation.w);
}
void chegou_m0(const std_msgs::msg::Float64 & msg) { ticks[0] = msg.data; chegou[0] = true; }
void chegou_m1(const std_msgs::msg::Float64 & msg) { ticks[1] = msg.data; chegou[1] = true; }
void chegou_m2(const std_msgs::msg::Float64 & msg) { ticks[2] = msg.data; chegou[2] = true; }

int main(int argc, char **argv) {
    rclcpp::init(argc, argv);
    no = rclcpp::Node::make_shared("odometria");
    
    
    auto sub = no->create_subscription<sensor_msgs::msg::Imu>("/imu", 10, chegou_imu);  // NOVO
    auto sub0 = no->create_subscription<std_msgs::msg::Float64>("/titan0/m_0/encoder", 10, chegou_m0);
    auto sub1 = no->create_subscription<std_msgs::msg::Float64>("/titan0/m_1/encoder", 10, chegou_m1);
    auto sub2 = no->create_subscription<std_msgs::msg::Float64>("/titan0/m_2/encoder", 10, chegou_m2);
    auto pub = no->create_publisher<nav_msgs::msg::Odometry>("/odom", 10);

    // espera chegar a primeira leitura dos três encoders
    while (rclcpp::ok() && !(chegou[0] && chegou[1] && chegou[2])) {
        rclcpp::spin_some(no);
    }
    for (int i = 0; i < 3; i++) ticks_antes[i] = ticks[i];
    RCLCPP_INFO(no->get_logger(), "Encoders OK, calculando a odometria...");
    heading_comeco = heading;

    int contador = 0;
    while (rclcpp::ok()) {
        rclcpp::spin_some(no);  // atualiza o ticks[] com o que chegou

        // 1) quanto cada roda andou desde a última volta do loop (m)
        double d[3];
        for (int i = 0; i < 3; i++) {
            double voltas = (ticks[i] - ticks_antes[i]) / TICKS_POR_VOLTA;
            d[i] = voltas * 2.0 * M_PI * RAIO_RODA;
            ticks_antes[i] = ticks[i];
        }

        // 2) CINEMÁTICA DIRETA: quanto o robô andou, do ponto de vista dele
        double frente = (d[1] - d[0]) / std::sqrt(3.0);
        double lado = (d[0] + d[1] - 2.0 * d[2]) / 3.0;
        double giro = (d[0] + d[1] + d[2]) / (3.0 * L);

        // 3) do ponto de vista do robô para o mapa, e soma na posição
        x += frente * std::cos(theta) - lado * std::sin(theta);
        y += frente * std::sin(theta) + lado * std::cos(theta);
        theta = M_PI / 2.0 + (heading - heading_comeco);

        // 4) publica no /odom
        nav_msgs::msg::Odometry odom;
        odom.header.stamp = no->now();
        odom.header.frame_id = "world";
        odom.child_frame_id = "base_link";
        odom.pose.pose.position.x = x;
        odom.pose.pose.position.y = y;
        odom.pose.pose.orientation.z = std::sin(theta / 2.0);  // ângulo -> quaternion
        odom.pose.pose.orientation.w = std::cos(theta / 2.0);
         odom.pose.pose.orientation.z = std::sin(theta / 2.0);  // ângulo -> quaternion
        odom.pose.pose.orientation.w = std::cos(theta / 2.0);
        odom.twist.twist.linear.x = frente / 0.05;  // NOVO: velocidade para a frente (m/s)
        pub->publish(odom);

        contador++;
        if (contador % 10 == 0) {  // escreve 2 vezes por segundo
            RCLCPP_INFO(no->get_logger(), "x: %.3f  y: %.3f  theta: %.1f graus", x, y, theta * 180.0 / M_PI);
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(50));  // 20 vezes por segundo
    }

    rclcpp::shutdown();
    return 0;
}
