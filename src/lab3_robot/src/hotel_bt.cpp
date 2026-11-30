#include <behaviortree_cpp/bt_factory.h>
#include <ament_index_cpp/get_package_share_directory.hpp>
#include <lab3_robot/hotel.hpp>
#include <rclcpp/rclcpp.hpp>
#include <chrono>
#include <thread>

int main(int argc, char** argv) {
    rclcpp::init(argc, argv);
    try {
        auto room = HotelRoom::from_env();
        BT::BehaviorTreeFactory factory;
        using S = BT::NodeStatus;
        auto status = [](bool ok) { return ok ? S::SUCCESS : S::FAILURE; };
        factory.registerSimpleCondition("CheckSupplies", [&](BT::TreeNode&) { return status(room.check_supplies()); });
        factory.registerSimpleAction("FetchSupplies", [&](BT::TreeNode&) { room.fetch_supplies(); return S::SUCCESS; });
        factory.registerSimpleCondition("CheckBed", [&](BT::TreeNode&) { return status(room.check_clean()); });
        factory.registerSimpleAction("CleanBed", [&](BT::TreeNode&) { return status(room.clean_once()); });
        factory.registerSimpleAction("ChangeLinen", [&](BT::TreeNode&) { room.change_linen(); return S::SUCCESS; });
        factory.registerSimpleAction("ChangeBlanket", [&](BT::TreeNode&) { room.change_blanket(); return S::SUCCESS; });
        // XML задає порядок виконання, альтернативи та обмеження повторів.
        const char* path = std::getenv("HOTEL_TREE");
        auto tree = factory.createTreeFromFile(path ? std::string(path) : ament_index_cpp::get_package_share_directory("lab3_robot") + "/config/hotel_tree.xml");
        auto result = tree.tickOnce();
        while (result == S::RUNNING && rclcpp::ok()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            result = tree.tickOnce();
        }
        room.finish(result == S::SUCCESS);
        rclcpp::shutdown();
        return result == S::SUCCESS ? 0 : 2;
    } catch (const std::exception& e) {
        std::cerr << e.what() << std::endl; rclcpp::shutdown(); return 1;
    }
}
