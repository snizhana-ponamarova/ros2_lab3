#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/float64.hpp>
#include <lab3_robot/regulator.hpp>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <vector>
#include <string>

int main(int argc, char** argv) {
    rclcpp::init(argc, argv);
    auto node = std::make_shared<rclcpp::Node>("p_controller");
    Params p;
    p.kp = node->declare_parameter("kp", 5.0);
    p.dt = node->declare_parameter("period", 0.05);
    p.amax = node->declare_parameter("amax", 0.5);
    p.target = node->declare_parameter("target", 0.05);
    p.duration = node->declare_parameter("duration", 12.0);
    double act = node->declare_parameter("actuation_delay", 0.1);
    double fb = node->declare_parameter("feedback_delay", 0.05);
    std::string out = node->declare_parameter("output_dir", std::string("results"));
    bool sweep = node->declare_parameter("sweep", true);
    try {
        std::filesystem::create_directories(out);
        auto position = node->create_publisher<std_msgs::msg::Float64>("joint_position", 10);
        auto velocity = node->create_publisher<std_msgs::msg::Float64>("joint_velocity", 10);
        auto summary = std::ofstream(out + "/summary.csv");
        if (!summary) throw std::runtime_error("Cannot write summary.csv");
        summary << "case,kp,period,actuation,feedback,compensation,overshoot_pct,tail_range_rad,final_error_rad\n";
        auto run = [&](const std::string& name, Params c) {
            auto data = simulate(c);
            std::ofstream file(out + "/" + name + ".csv");
            if (!file) throw std::runtime_error("Cannot write result file");
            file << "time,position,velocity,measured_position,measured_velocity,predicted_position,command,applied_command,target\n" << std::setprecision(10);
            double max_x = data.front().x, tail_min = data.back().x, tail_max = data.back().x;
            for (auto s : data) {
                file << s.t << ',' << s.x << ',' << s.v << ',' << s.measured_x << ',' << s.measured_v << ',' << s.predicted_x << ',' << s.command << ',' << s.applied << ',' << c.target << '\n';
                max_x = std::max(max_x, s.x);
                if (s.t >= c.duration * 0.75) { tail_min = std::min(tail_min, s.x); tail_max = std::max(tail_max, s.x); }
                std_msgs::msg::Float64 msg; msg.data = s.x; position->publish(msg); msg.data = s.v; velocity->publish(msg);
            }
            double over = c.target > 0 ? std::max(0.0, (max_x-c.target)/c.target*100) : 0;
            double error = c.target - data.back().x;
            summary << name << ',' << c.kp << ',' << c.dt << ',' << c.act << ',' << c.feedback << ',' << c.compensate << ',' << over << ',' << tail_max-tail_min << ',' << error << '\n';
            RCLCPP_INFO(node->get_logger(), "%s: Kp=%.2f T=%.3f delay=%.3f | overshoot=%.2f%%, tail range=%.6f rad, final error=%.6f rad", name.c_str(), c.kp, c.dt, c.act+c.feedback, over, tail_max-tail_min, error);
        };
        run("no_delay", p);
        p.act = act; p.feedback = fb;
        run("with_delay", p);
        p.compensate = true; run("compensated", p); p.compensate = false;
        if (sweep) {
            auto c = p; c.kp = 2.0; run("kp_2", c); c.kp = 8.0; run("kp_8", c);
            c = p; c.dt = 0.025; c.act = 0.1; c.feedback = 0.05; run("period_25ms", c);
            c.dt = 0.1; c.act = 0.1; c.feedback = 0.1; run("period_100ms", c);
            c = p; c.dt = 0.05; c.act = 0.05; c.feedback = 0.05; run("delay_100ms", c);
            c.act = 0.2; c.feedback = 0.05; run("delay_250ms", c);
        }
        RCLCPP_INFO(node->get_logger(), "Simulation complete. CSV saved in %s", out.c_str());
    } catch (const std::exception& e) { RCLCPP_ERROR(node->get_logger(), "%s", e.what()); rclcpp::shutdown(); return 1; }
    rclcpp::shutdown(); return 0;
}
