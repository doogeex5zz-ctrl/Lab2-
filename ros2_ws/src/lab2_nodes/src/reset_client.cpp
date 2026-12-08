#include <chrono>
#include <future>
#include <memory>
#include <thread>

#include "rclcpp/rclcpp.hpp"
#include "lab2_interfaces/srv/reset_filter.hpp"

using ResetFilter = lab2_interfaces::srv::ResetFilter;
using namespace std::chrono_literals;

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<rclcpp::Node>("reset_filter_client");

  auto client = node->create_client<ResetFilter>("ResetFilter");
  client->configure_introspection(
    node->get_clock(),
    rclcpp::SystemDefaultsQoS(),
    RCL_SERVICE_INTROSPECTION_CONTENTS);

  if (!client->wait_for_service(3s)) {
    RCLCPP_WARN(node->get_logger(), "Сервіс ResetFilter недоступний після 3 с очікування.");
    rclcpp::shutdown();
    return 1;
  }

  // Запускаємо Executor у фоновому потоці, щоб future.wait_for() міг отримати відповідь
  rclcpp::executors::SingleThreadedExecutor executor;
  executor.add_node(node);
  std::thread spin_thread([&executor]() { executor.spin(); });

  auto request = std::make_shared<ResetFilter::Request>();
  RCLCPP_INFO(node->get_logger(), "Надсилаємо асинхронний запит до ResetFilter...");
  auto future = client->async_send_request(request).future;

  if (future.wait_for(5s) == std::future_status::ready) {
    auto response = future.get();
    RCLCPP_INFO(
      node->get_logger(),
      "Відповідь отримано: success=%s, message='%s'",
      response->success ? "true" : "false",
      response->message.c_str());
  } else {
    RCLCPP_ERROR(node->get_logger(), "Таймаут очікування відповіді від сервісу ResetFilter!");
  }

  executor.cancel();
  spin_thread.join();
  rclcpp::shutdown();
  return 0;
}