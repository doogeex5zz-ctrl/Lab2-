#include <functional>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "rclcpp/rclcpp.hpp"
#include "rclcpp_action/rclcpp_action.hpp"
#include "lab2_interfaces/action/process_array.hpp"

using ProcessArray = lab2_interfaces::action::ProcessArray;
using GoalHandleProcessArray = rclcpp_action::ServerGoalHandle<ProcessArray>;

class ArrayActionServer : public rclcpp::Node
{
public:
  ArrayActionServer()
  : Node("array_action_server")
  {
    action_server_ = rclcpp_action::create_server<ProcessArray>(
      this,
      "process_array",
      std::bind(&ArrayActionServer::handle_goal, this, std::placeholders::_1, std::placeholders::_2),
      std::bind(&ArrayActionServer::handle_cancel, this, std::placeholders::_1),
      std::bind(&ArrayActionServer::handle_accepted, this, std::placeholders::_1));

    RCLCPP_INFO(this->get_logger(), "Action-сервер /process_array готовий до прийому цілей.");
  }

private:
  rclcpp_action::GoalResponse handle_goal(
    const rclcpp_action::GoalUUID & /*uuid*/,
    std::shared_ptr<const ProcessArray::Goal> goal)
  {
    RCLCPP_INFO(this->get_logger(), "Отримано ціль: масив із %zu елементів.", goal->data.size());
    if (goal->data.empty()) {
      RCLCPP_WARN(this->get_logger(), "Масив порожній — ціль відхилено.");
      return rclcpp_action::GoalResponse::REJECT;
    }
    return rclcpp_action::GoalResponse::ACCEPT_AND_EXECUTE;
  }

  rclcpp_action::CancelResponse handle_cancel(
    const std::shared_ptr<GoalHandleProcessArray> /*goal_handle*/)
  {
    RCLCPP_INFO(this->get_logger(), "Отримано запит на скасування цілі.");
    return rclcpp_action::CancelResponse::ACCEPT;
  }

  void handle_accepted(const std::shared_ptr<GoalHandleProcessArray> goal_handle)
  {
    // Асинхронне виконання обробки в окремому потоці, щоб не блокувати Executor
    std::thread{std::bind(&ArrayActionServer::execute, this, std::placeholders::_1), goal_handle}.detach();
  }

  void execute(const std::shared_ptr<GoalHandleProcessArray> goal_handle)
  {
    RCLCPP_INFO(this->get_logger(), "Початок обробки масиву в окремому потоці...");
    rclcpp::Rate loop_rate(2);  // 2 Гц (0.5 с на елемент)

    const auto goal = goal_handle->get_goal();
    auto feedback = std::make_shared<ProcessArray::Feedback>();
    auto result = std::make_shared<ProcessArray::Result>();

    const size_t total = goal->data.size();
    result->result.reserve(total);

    for (size_t i = 0; i < total && rclcpp::ok(); ++i) {
      if (goal_handle->is_canceling()) {
        result->succeeded = false;
        goal_handle->canceled(result);
        RCLCPP_INFO(this->get_logger(), "Обробку скасовано на елементі %zu/%zu.", i, total);
        return;
      }

      result->result.push_back(goal->data[i] * 2);

      feedback->progress = (static_cast<float>(i + 1) / static_cast<float>(total)) * 100.0f;
      feedback->status = "Processing (" + std::to_string(i + 1) + "/" + std::to_string(total) +
        ") | Succeeded: false";
      goal_handle->publish_feedback(feedback);
      RCLCPP_INFO(this->get_logger(), "Feedback: %.1f%% — %s", feedback->progress, feedback->status.c_str());

      loop_rate.sleep();
    }

    if (rclcpp::ok()) {
      feedback->progress = 100.0f;
      feedback->status = "Completed | Succeeded: true";
      goal_handle->publish_feedback(feedback);

      result->succeeded = true;
      goal_handle->succeed(result);
      RCLCPP_INFO(this->get_logger(), "Ціль успішно виконана (Succeeded).");
    }
  }

  rclcpp_action::Server<ProcessArray>::SharedPtr action_server_;
};

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<ArrayActionServer>());
  rclcpp::shutdown();
  return 0;
}