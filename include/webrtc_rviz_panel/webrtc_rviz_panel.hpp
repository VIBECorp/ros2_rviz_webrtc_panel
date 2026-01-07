#pragma once

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QTimer>
#include <QDesktopServices>
#include <QUrl>
#ifdef USE_WEBENGINE
#include <QtWebEngineWidgets/QWebEngineView>
#endif
#include <rviz_common/panel.hpp>
#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/string.hpp>
#include <rclcpp/executors/single_threaded_executor.hpp>

namespace webrtc_rviz_panel {

class WebRTCRvizPanel final : public rviz_common::Panel
{
  Q_OBJECT
public:
  WebRTCRvizPanel(QWidget* parent = nullptr);
  ~WebRTCRvizPanel() override;

  void onInitialize() override;
  void save(rviz_common::Config config) const override;
  void load(const rviz_common::Config& config) override;

private Q_SLOTS:
  void onUrlChanged();
  void onConnectClicked();
  void onOpenBrowserClicked();
  void onServerUrlReceived(const std_msgs::msg::String::SharedPtr msg);
  void onTimerTick();
#ifdef USE_WEBENGINE
  void onLoadFinished(bool success);
#endif

private:
  void updateWebView();
  void subscribeToServerUrl();

  // GUI
  QLineEdit* url_edit_{};
  QPushButton* connect_button_{};
  QPushButton* use_topic_button_{};
  QPushButton* open_browser_button_{};
  QLabel* status_label_{};
#ifdef USE_WEBENGINE
  QWebEngineView* web_view_{};
#else
  QLabel* info_label_{};
#endif
  QVBoxLayout* main_layout_{};
  QTimer timer_;
  
  // ROS
  rclcpp::Node::SharedPtr node_{};
  rclcpp::executors::SingleThreadedExecutor::SharedPtr executor_{};
  rclcpp::Subscription<std_msgs::msg::String>::SharedPtr server_url_sub_{};
  
  QString current_url_{};
  bool use_topic_{false};
};

}  // namespace webrtc_rviz_panel

