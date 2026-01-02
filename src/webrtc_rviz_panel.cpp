#include "webrtc_rviz_panel/webrtc_rviz_panel.hpp"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QWebEngineView>

#include <pluginlib/class_list_macros.hpp>

namespace webrtc_rviz_panel {

WebRTCRvizPanel::WebRTCRvizPanel(QWidget* parent)
  : rviz_common::Panel(parent)
{
  setObjectName("WebRTCRvizPanel");
  setWindowTitle("WebRTC Stream Viewer");

  // 메인 레이아웃
  main_layout_ = new QVBoxLayout(this);
  
  // URL 입력 섹션
  auto* url_layout = new QHBoxLayout();
  url_edit_ = new QLineEdit("http://localhost:8081");
  url_edit_->setPlaceholderText("http://localhost:8081");
  connect_button_ = new QPushButton("연결");
  use_topic_button_ = new QPushButton("Topic 사용");
  use_topic_button_->setCheckable(true);
  
  url_layout->addWidget(new QLabel("서버 URL:"));
  url_layout->addWidget(url_edit_);
  url_layout->addWidget(connect_button_);
  url_layout->addWidget(use_topic_button_);
  
  // 상태 레이블
  status_label_ = new QLabel("상태: 준비됨");
  status_label_->setStyleSheet("QLabel { background-color: #E3F2FD; padding: 5px; }");
  
  // 웹뷰
  web_view_ = new QWebEngineView();
  web_view_->setMinimumHeight(400);
  
  // 레이아웃 구성
  main_layout_->addLayout(url_layout);
  main_layout_->addWidget(status_label_);
  main_layout_->addWidget(web_view_, 1);  // 스트레치 팩터 1
  
  // 시그널 연결
  connect(connect_button_, &QPushButton::clicked, this, &WebRTCRvizPanel::onConnectClicked);
  connect(use_topic_button_, &QPushButton::toggled, this, &WebRTCRvizPanel::subscribeToServerUrl);
  connect(url_edit_, &QLineEdit::returnPressed, this, &WebRTCRvizPanel::onConnectClicked);
  connect(&timer_, &QTimer::timeout, this, &WebRTCRvizPanel::onTimerTick);
  connect(web_view_, &QWebEngineView::loadFinished, this, &WebRTCRvizPanel::onLoadFinished);
  
  current_url_ = url_edit_->text();
  
  // 타이머 시작 (50ms마다 실행)
  timer_.start(50);
}

WebRTCRvizPanel::~WebRTCRvizPanel() = default;

void WebRTCRvizPanel::onInitialize()
{
  // ROS 노드 생성
  node_ = std::make_shared<rclcpp::Node>("webrtc_rviz_panel");
  executor_ = std::make_shared<rclcpp::executors::SingleThreadedExecutor>();
  executor_->add_node(node_);
  
  // 초기 웹뷰 업데이트
  updateWebView();
}

void WebRTCRvizPanel::save(rviz_common::Config config) const
{
  rviz_common::Panel::save(config);
  config.mapSetValue("url", url_edit_->text());
  config.mapSetValue("use_topic", use_topic_button_->isChecked());
}

void WebRTCRvizPanel::load(const rviz_common::Config& config)
{
  rviz_common::Panel::load(config);
  QString url;
  bool use_topic;
  if (config.mapGetString("url", &url)) {
    url_edit_->setText(url);
    current_url_ = url;
  }
  if (config.mapGetBool("use_topic", &use_topic)) {
    use_topic_button_->setChecked(use_topic);
    subscribeToServerUrl();
  }
  updateWebView();
}

void WebRTCRvizPanel::onUrlChanged()
{
  current_url_ = url_edit_->text();
}

void WebRTCRvizPanel::onConnectClicked()
{
  current_url_ = url_edit_->text();
  use_topic_ = false;
  use_topic_button_->setChecked(false);
  updateWebView();
}

void WebRTCRvizPanel::onServerUrlReceived(const std_msgs::msg::String::SharedPtr msg)
{
  if (use_topic_) {
    QString topic_url = QString::fromStdString(msg->data);
    if (topic_url != current_url_) {
      current_url_ = topic_url;
      url_edit_->setText(topic_url);
      updateWebView();
      status_label_->setText(QString("상태: Topic에서 URL 수신: %1").arg(topic_url));
    }
  }
}

void WebRTCRvizPanel::updateWebView()
{
  if (!current_url_.isEmpty()) {
    web_view_->load(QUrl(current_url_));
    status_label_->setText(QString("상태: 연결 중... %1").arg(current_url_));
  }
}

void WebRTCRvizPanel::onLoadFinished(bool success)
{
  if (success) {
    status_label_->setText(QString("상태: 연결됨 - %1").arg(current_url_));
  } else {
    status_label_->setText(QString("상태: 연결 실패 - %1").arg(current_url_));
  }
}

void WebRTCRvizPanel::subscribeToServerUrl()
{
  use_topic_ = use_topic_button_->isChecked();
  
  if (use_topic_) {
    // Topic 구독 시작
    if (!server_url_sub_) {
      server_url_sub_ = node_->create_subscription<std_msgs::msg::String>(
        "webrtc_server_url", 10,
        [this](const std_msgs::msg::String::SharedPtr msg) {
          this->onServerUrlReceived(msg);
        });
    }
    status_label_->setText("상태: Topic 구독 중... (webrtc_server_url)");
    url_edit_->setEnabled(false);
  } else {
    // Topic 구독 중지
    server_url_sub_.reset();
    status_label_->setText("상태: 수동 입력 모드");
    url_edit_->setEnabled(true);
  }
}

void WebRTCRvizPanel::onTimerTick()
{
  // ROS 메시지 처리
  if (executor_) {
    executor_->spin_some();
  }
}

}  // namespace webrtc_rviz_panel

PLUGINLIB_EXPORT_CLASS(webrtc_rviz_panel::WebRTCRvizPanel, rviz_common::Panel)

