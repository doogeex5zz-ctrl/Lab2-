#include <algorithm>
#include <cctype>
#include <memory>
#include <string>

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/string.hpp"
#include "lab2_interfaces/srv/reset_filter.hpp"

using ResetFilter = lab2_interfaces::srv::ResetFilter;

class DataFilterNode : public rclcpp::Node
{
public:
  DataFilterNode()
  : Node("data_filter"), processed_count_(0)
  {
    // Пункт 3: QoS профіль transient_local глибиною 1
    rclcpp::QoS pub_qos(rclcpp::KeepLast(1));
    pub_qos.transient_local();
    pub_qos.reliable();

    // Пункт 4: Підтримка перевизначення Depth, Reliability, Durability
    rclcpp::PublisherOptions pub_options;
    pub_options.qos_overriding_options = rclcpp::QosOverridingOptions({
      rclcpp::QosPolicyKind::Depth,
      rclcpp::QosPolicyKind::Reliability,
      rclcpp::QosPolicyKind::Durability
    });

    // Пункт 2: Lazy Publisher через matched_callback
    pub_options.event_callbacks.matched_callback =
      [this](rclcpp::MatchedInfo & info) {
        if (info.current_count > 0 && !sub_) {
          RCLCPP_INFO(
            this->get_logger(),
            "Слухач підключився до uppercase_topic (count=%zu). Створюємо підписку на input_topic.",
            info.current_count);
          sub_ = this->create_subscription<std_msgs::msg::String>(
            "input_topic",
            rclcpp::QoS(10),
            std::bind(&DataFilterNode::input_callback, this, std::placeholders::_1));
        } else if (info.current_count == 0 && sub_) {
          RCLCPP_INFO(
            this->get_logger(),
            "Слухачів на uppercase_topic не залишилось (count=0). Вимикаємо підписку на input_topic.");
          sub_.reset();
        }
      };

    pub_ = this->create_publisher<std_msgs::msg::String>("uppercase_topic", pub_qos, pub_options);

    // Пункт 5: Сервісний сервер ResetFilter + інтроспекція
    reset_srv_ = this->create_service<ResetFilter>(
      "ResetFilter",
      std::bind(
        &DataFilterNode::handle_reset, this,
        std::placeholders::_1, std::placeholders::_2));

    reset_srv_->configure_introspection(
      this->get_clock(),
      rclcpp::SystemDefaultsQoS(),
      RCL_SERVICE_INTROSPECTION_CONTENTS);

    RCLCPP_INFO(this->get_logger(), "Вузол data_filter запущено (очікування слухачів на uppercase_topic).");
  }

private:
  void input_callback(const std_msgs::msg::String::SharedPtr msg)
  {
    std::string text = msg->data;
    std::transform(
      text.begin(), text.end(), text.begin(),
      [](unsigned char c) { return static_cast<char>(std::toupper(c)); });

    std_msgs::msg::String out_msg;
    out_msg.data = text;
    pub_->publish(out_msg);

    ++processed_count_;
    RCLCPP_INFO(
      this->get_logger(),
      "Оброблено [#%zu]: '%s' -> '%s'",
      processed_count_, msg->data.c_str(), out_msg.data.c_str());
  }

  void handle_reset(
    const std::shared_ptr<ResetFilter::Request> /*request*/,
    std::shared_ptr<ResetFilter::Response> response)
  {
    size_t prev_count = processed_count_;
    processed_count_ = 0;

    response->success = true;
    response->message = "Filter reset completed. Cleared processed count: " + std::to_string(prev_count);
    RCLCPP_INFO(this->get_logger(), "Викликано ResetFilter: лічильник скинуто з %zu до 0.", prev_count);
  }

  rclcpp::Publisher<std_msgs::msg::String>::SharedPtr pub_;
  rclcpp::Subscription<std_msgs::msg::String>::SharedPtr sub_;
  rclcpp::Service<ResetFilter>::SharedPtr reset_srv_;
  size_t processed_count_;
};

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<DataFilterNode>());
  rclcpp::shutdown();
  return 0;
}