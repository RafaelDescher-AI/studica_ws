#include <SDL2/SDL.h>
#include <cmath>  // NOVO: atan2, cos, sin

#include "geometry_msgs/msg/twist.hpp"
#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/imu.hpp"  // NOVO

const double VELOCIDADE = 0.2;  // m/s, teclas de andar
const double GIRO = 0.5;        // rad/s, teclas de girar

// Igual o gamepad1 da FTC: cada tecla é true enquanto está apertada
struct Teclado {
    bool w, a, s, d, q, e, espaco, r, lshift, f;  // NOVO: r
};

Teclado teclado1;

double heading = 0;       // NOVO: para onde o robô aponta, segundo a IMU (rad)
double heading_zero = 0;
double v = VELOCIDADE;  // NOVO: o heading que conta como "frente da arena"

// Lê o teclado e preenche o teclado1. Chame uma vez em cada volta do while
void atualizar_teclado() {
    const Uint8 * t = SDL_GetKeyboardState(NULL);  // 1 = apertada, 0 = solta
    teclado1.w = t[SDL_SCANCODE_W];
    teclado1.a = t[SDL_SCANCODE_A];
    teclado1.s = t[SDL_SCANCODE_S];
    teclado1.d = t[SDL_SCANCODE_D];
    teclado1.q = t[SDL_SCANCODE_Q];
    teclado1.e = t[SDL_SCANCODE_E];
    teclado1.f = t[SDL_SCANCODE_F];
    teclado1.espaco = t[SDL_SCANCODE_SPACE];
    teclado1.r = t[SDL_SCANCODE_R];  // NOVO
    teclado1.lshift = t[SDL_SCANCODE_LSHIFT];
}

// NOVO: roda toda vez que chega mensagem no /imu
void chegou_imu(const sensor_msgs::msg::Imu & msg) {
    heading = 2 * std::atan2(msg.orientation.z, msg.orientation.w);
}

int main(int argc, char ** argv) {
    rclcpp::init(argc, argv, rclcpp::InitOptions(), rclcpp::SignalHandlerOptions::None);
    auto no = rclcpp::Node::make_shared("teclado_wasd");
    auto pub = no->create_publisher<geometry_msgs::msg::Twist>("/cmd_vel", 10);
    auto sub = no->create_subscription<sensor_msgs::msg::Imu>("/imu", 10, chegou_imu);  // NOVO

    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window * janela = SDL_CreateWindow("Teclado do robo",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 300, 200, 0);

    printf("Clique na janela. W/S/A/D: andar na arena  Q/E: girar  Espaco: freio  R: esta e a frente\n");
    printf("Para sair: feche a janela ou Ctrl+C aqui\n");

    bool rodando = true;
    bool arena = true;
    bool f_antes = false;

    while (rodando) {
        SDL_Event evento;
        while (SDL_PollEvent(&evento)) {
            if (evento.type == SDL_QUIT) rodando = false;
        }
        rclcpp::spin_some(no);  // NOVO: deixa o chegou_imu rodar, se chegou mensagem
        atualizar_teclado();


               // toque no F: troca entre normal e devagar
        if (teclado1.f && !f_antes) {
            arena = !arena;
            printf("Modo: %s\n", arena ? "arena" : "robo");
        }
        if (teclado1.r) heading_zero = heading;  // NOVO: para onde aponta agora vira a frente
       


        // NOVO: 1. para onde ir, NA ARENA
        double frente = 0, esquerda = 0;
        if (teclado1.lshift) v = 2 * VELOCIDADE;
        else v = VELOCIDADE;
        if (teclado1.w) frente += v;
        if (teclado1.s) frente -= v;
        if (teclado1.a) esquerda += v;
        if (teclado1.d) esquerda -= v;

        // NOVO: 2. gira essa direção para o ponto de vista do robô
        double h = heading - heading_zero;  // quanto o robô girou desde a "frente"
        if( arena == false){h = 0;}
        geometry_msgs::msg::Twist cmd;
        cmd.linear.x = frente * std::cos(h) + esquerda * std::sin(h);
        cmd.linear.y = -frente * std::sin(h) + esquerda * std::cos(h);

        if (teclado1.q) cmd.angular.z += GIRO;
        if (teclado1.e) cmd.angular.z -= GIRO;
        if (teclado1.espaco) cmd = geometry_msgs::msg::Twist();  // freio: tudo 0

        pub->publish(cmd);
        SDL_Delay(20);
        f_antes = teclado1.f; 
    }

    pub->publish(geometry_msgs::msg::Twist());
    SDL_DestroyWindow(janela);
    SDL_Quit();
    rclcpp::shutdown();
    return 0;
}
