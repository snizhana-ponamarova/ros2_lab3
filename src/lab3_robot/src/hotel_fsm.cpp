#include <smacc2/smacc.hpp>
#include <lab3_robot/hotel.hpp>

namespace hotel {
using smacc2::Transition;
namespace mpl = boost::mpl;
namespace sc = boost::statechart;
using namespace smacc2::default_transition_tags;
struct CheckSupplies; struct FetchSupplies; struct CheckBed;
struct CleanBed; struct ChangeLinen; struct ChangeBlanket; struct Done; struct Failed;
struct EvNext : sc::event<EvNext> {};
struct EvMissing : sc::event<EvMissing> {};
struct EvStained : sc::event<EvStained> {};
struct EvRetry : sc::event<EvRetry> {};
struct EvFailed : sc::event<EvFailed> {};

struct HotelMachine : smacc2::SmaccStateMachineBase<HotelMachine, CheckSupplies> {
    using SmaccStateMachineBase::SmaccStateMachineBase;
    HotelRoom room;
    void onInitialize() override { room = HotelRoom::from_env(); }
};
struct CheckSupplies : smacc2::SmaccState<CheckSupplies, HotelMachine> {
    using SmaccState::SmaccState;
    using reactions = mpl::list<Transition<EvNext, CheckBed>, Transition<EvMissing, FetchSupplies>>;
    static void staticConfigure() {} void runtimeConfigure() {}
    void onEntry() {
        if (context<HotelMachine>().room.check_supplies()) postEvent<EvNext>();
        else postEvent<EvMissing>();
    }
};
struct FetchSupplies : smacc2::SmaccState<FetchSupplies, HotelMachine> {
    using SmaccState::SmaccState;
    using reactions = mpl::list<Transition<EvNext, CheckBed>>;
    static void staticConfigure() {} void runtimeConfigure() {}
    void onEntry() { context<HotelMachine>().room.fetch_supplies(); postEvent<EvNext>(); }
};
struct CheckBed : smacc2::SmaccState<CheckBed, HotelMachine> {
    using SmaccState::SmaccState;
    using reactions = mpl::list<Transition<EvNext, ChangeLinen>, Transition<EvStained, CleanBed>>;
    static void staticConfigure() {} void runtimeConfigure() {}
    void onEntry() {
        if (context<HotelMachine>().room.check_clean()) postEvent<EvNext>();
        else postEvent<EvStained>();
    }
};
struct CleanBed : smacc2::SmaccState<CleanBed, HotelMachine> {
    using SmaccState::SmaccState;
    using reactions = mpl::list<Transition<EvNext, ChangeLinen>, Transition<EvRetry, CleanBed>, Transition<EvFailed, Failed>>;
    static void staticConfigure() {} void runtimeConfigure() {}
    void onEntry() {
        auto& room = context<HotelMachine>().room;
        if (room.clean_once()) postEvent<EvNext>();
        else if (room.attempts < 3) postEvent<EvRetry>();
        else postEvent<EvFailed>();
    }
};
struct ChangeLinen : smacc2::SmaccState<ChangeLinen, HotelMachine> {
    using SmaccState::SmaccState;
    using reactions = mpl::list<Transition<EvNext, ChangeBlanket>>;
    static void staticConfigure() {} void runtimeConfigure() {}
    void onEntry() { context<HotelMachine>().room.change_linen(); postEvent<EvNext>(); }
};
struct ChangeBlanket : smacc2::SmaccState<ChangeBlanket, HotelMachine> {
    using SmaccState::SmaccState;
    using reactions = mpl::list<Transition<EvNext, Done>>;
    static void staticConfigure() {} void runtimeConfigure() {}
    void onEntry() { context<HotelMachine>().room.change_blanket(); postEvent<EvNext>(); }
};
struct Done : smacc2::SmaccState<Done, HotelMachine> {
    using SmaccState::SmaccState;
    using reactions = mpl::list<>;
    static void staticConfigure() {} void runtimeConfigure() {}
    void onEntry() { context<HotelMachine>().room.finish(true); }
};
struct Failed : smacc2::SmaccState<Failed, HotelMachine> {
    using SmaccState::SmaccState;
    using reactions = mpl::list<>;
    static void staticConfigure() {} void runtimeConfigure() {}
    void onEntry() { context<HotelMachine>().room.finish(false); }
};
}
int main(int argc, char** argv) {
    try { (void)HotelRoom::from_env(); }
    catch (const std::exception& e) { std::cerr << e.what() << std::endl; return 1; }
    rclcpp::init(argc, argv);
    smacc2::run<hotel::HotelMachine>();
    if (rclcpp::ok()) rclcpp::shutdown();
    return 0;
}
