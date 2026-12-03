#include <algorithm>
#include <chrono>
#include <cmath>
#include <string>
#include <thread>

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/float64.hpp"

// ---- medidas do robô (as mesmas do sim.yaml) ----
const double L = 0.18;            // distância do centro do robô até cada roda (m)
const double RAIO_RODA = 0.05;    // raio da roda (m)
const double RPM_MAX = 120.0;     // rpm do motor com duty 1.0
const double ANGULO_RODA[3] = {60.0, -60.0, 180.0};  // onde fica cada roda (graus)

// velocidade da borda da roda com duty 1.0, em m/s (cerca de 0,63 m/s)
const double V_MAX = RPM_MAX / 60.0 * 2.0 * M_PI * RAIO_RODA;

rclcpp::Node::SharedPtr no;
rclcpp::Publisher<std_msgs::msg::Float64>::SharedPtr motores[3];

void set_speed(int motor, double duty) {
    std_msgs::msg::Float64 msg;
    msg.data = duty;
    motores[motor]->publish(msg);
}

void mover(double duty0, double duty1, double duty2, double segundos) {
    int vezes = segundos * 10;
    for (int i = 0; i < vezes && rclcpp::ok(); i++) {
        set_speed(0, duty0);
        set_speed(1, duty1);
        set_speed(2, duty2);
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        
    }
}

void parar() {
    if (rclcpp::ok()) {
        set_speed(0, 0.0);
        set_speed(1, 0.0);
        set_speed(2, 0.0);
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
}

// CINEMÁTICA INVERSA: velocidade do robô -> duty de cada motor
//   vx: para a frente (m/s)   vy: para a esquerda (m/s)   w: giro anti-horário (rad/s)
void andar(double vx, double vy, double w, double segundos) {
    double duty[3];
    for (int i = 0; i < 3; i++) {
        double a = ANGULO_RODA[i] * M_PI / 180.0;             // graus -> radianos
        double v_roda = -std::sin(a) * vx + std::cos(a) * vy + L * w;  // m/s
        duty[i] = v_roda / V_MAX;                            // m/s -> duty
    }

    // se algum motor passou de 1.0, diminui os três na mesma proporção
    double maior = std::max({std::fabs(duty[0]), std::fabs(duty[1]), std::fabs(duty[2])});
    if (maior > 1.0) {
        RCLCPP_WARN(no->get_logger(), "Rápido demais: reduzindo os três motores");
        for (int i = 0; i < 3; i++) duty[i] = duty[i] / maior;
    }

    // soma a zona morta: o motor perde 0,05, então mandamos 0,05 a mais
for (int i = 0; i < 3; i++) {
    if (std::fabs(duty[i]) > 0.001) {
        duty[i] = std::copysign(0.05 + 0.95 * std::fabs(duty[i]), duty[i]);
    }
}


    RCLCPP_INFO(no->get_logger(), "duty: m_0 = %.2f  m_1 = %.2f  m_2 = %.2f", duty[0], duty[1], duty[2]);
    mover(duty[0], duty[1], duty[2], segundos);
    parar();
}

int main(int argc, char **argv) {
    rclcpp::init(argc, argv);
    no = rclcpp::Node::make_shared("cinematica");

    for (int m = 0; m < 3; m++) {
        std::string topico = "/titan0/m_" + std::to_string(m) + "/cmd";
        motores[m] = no->create_publisher<std_msgs::msg::Float64>(topico, 10);
    }

    RCLCPP_INFO(no->get_logger(), "arruma o robo para o canto");
    andar(0.0, -0.12, 0.0, 1.0);



        RCLCPP_INFO(no->get_logger(), "Para andar reto: 0,25 m/s por 4 s (1 m)");
        andar(0.25, 0.0, 0.0, 1.0);

        RCLCPP_INFO(no->get_logger(), "Para andar reto: 0,25 m/s por 4 s (1 m)");
        andar(0.0, 0.25, 0.0, 1.0);

        RCLCPP_INFO(no->get_logger(), "Para andar reto: 0,25 m/s por 4 s (1 m)");
        andar(-0.25, 0.0, 0.0, 1.0);

        RCLCPP_INFO(no->get_logger(), "Para andar reto: 0,25 m/s por 4 s (1 m)");
        andar(0.0, -0.25, 0.0, 1.0);


    
    RCLCPP_INFO(no->get_logger(), "Parado");
    parar();

    rclcpp::shutdown();
    return 0;
}
