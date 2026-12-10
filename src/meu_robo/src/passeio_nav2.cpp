// Pede para o Nav2 passar por uma lista de pontos da arena (a ação follow_waypoints).
#include "geometry_msgs/msg/pose_stamped.hpp"
#include "nav2_msgs/action/follow_waypoints.hpp"
#include "rclcpp/rclcpp.hpp"
#include "rclcpp_action/rclcpp_action.hpp"

// Nome curto para o tipo da ação (senão teria que escrever o nome inteiro toda vez)
using FollowWaypoints = nav2_msgs::action::FollowWaypoints;

rclcpp::Node::SharedPtr no;

// Um ponto da arena, em metros, com o robô virado para a direita (w = 1)
geometry_msgs::msg::PoseStamped ponto(double x, double y) {
    geometry_msgs::msg::PoseStamped p;
    p.header.frame_id = "world";
    p.pose.position.x = x;
    p.pose.position.y = y;
    p.pose.orientation.w = 1.0;
    return p;
}

int main(int argc, char ** argv) {
    rclcpp::init(argc, argv);
    no = rclcpp::Node::make_shared("passeio_nav2");

    auto cliente = rclcpp_action::create_client<FollowWaypoints>(no, "/follow_waypoints");

    RCLCPP_INFO(no->get_logger(), "Esperando o Nav2 ficar pronto...");
    cliente->wait_for_action_server();

    // O passeio: zigue-zague por fora das duas paredes do meio
    FollowWaypoints::Goal pedido;
    pedido.poses.push_back(ponto(1.79, 1.50));
    pedido.poses.push_back(ponto(1.10, 1.50));
    pedido.poses.push_back(ponto(1.10, 0.50));
    pedido.poses.push_back(ponto(0.40, 0.50));
    pedido.poses.push_back(ponto(0.40, 1.50));

    // 1) Mandar o pedido e esperar o Nav2 dizer se aceitou
    auto envio = cliente->async_send_goal(pedido);
    rclcpp::spin_until_future_complete(no, envio);
    auto aceito = envio.get();

    if (!aceito) {
        RCLCPP_ERROR(no->get_logger(), "O Nav2 recusou o pedido");
        rclcpp::shutdown();
        return 1;
    }
    RCLCPP_INFO(no->get_logger(), "Pedido aceito, andando...");

    // 2) Esperar o robô terminar o passeio inteiro
    auto fim = cliente->async_get_result(aceito);
    rclcpp::spin_until_future_complete(no, fim);
    auto resultado = fim.get();

    RCLCPP_INFO(no->get_logger(), "Terminou! Pontos que não deu para alcançar: %zu",
                resultado.result->missed_waypoints.size());

    rclcpp::shutdown();
    return 0;
}
