#include "main-window.h"
#include "enter-submit-plain-text-edit.h"
#include <QByteArray>
#include <QDebug>
#include <QFrame>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QString>
#include <QTextBlockFormat>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextEdit>
#include <QUrl>
#include <QVBoxLayout>
#include <QWidget>

namespace {
constexpr auto kSendSymbol{"\u2191"};
constexpr auto kStopSymbol{"\u25A0"};
} // namespace

MainWindow::MainWindow() {

  QWidget *widget{new QWidget};
  setCentralWidget(widget);

  network_manager_ = new QNetworkAccessManager(this);

  welcome_message_ = new QLabel("Hi, type a message when ready");
  welcome_message_->setObjectName("welcome_message");

  output_view_ = new QTextEdit;
  output_view_->setObjectName("output_view");
  output_view_->setReadOnly(true);
  output_view_->setFrameShape(QFrame::NoFrame);
  output_view_->setVisible(false);

  prompt_edit_ = new EnterSubmitPlainTextEdit;
  prompt_edit_->setPlaceholderText("Type a message...");
  prompt_edit_->setFixedHeight(
      prompt_edit_->fontMetrics().lineSpacing() * 3 +
      static_cast<int>(prompt_edit_->document()->documentMargin()) * 2);
  prompt_edit_->setFrameShape(QFrame::NoFrame);

  send_button_ = new QPushButton(kSendSymbol);
  send_button_->setAttribute(Qt::WA_LayoutUsesWidgetRect);
  send_button_->setObjectName("send_button");
  send_button_->setFixedSize(36, 36);
  send_button_->setToolTip("send message");

  stop_button_ = new QPushButton(kStopSymbol);
  stop_button_->setAttribute(Qt::WA_LayoutUsesWidgetRect);
  stop_button_->setObjectName("stop_button");
  stop_button_->setFixedSize(36, 36);
  stop_button_->setToolTip("stop response");

  connect(send_button_, &QPushButton::clicked, this, &MainWindow::OnSubmit);
  connect(stop_button_, &QPushButton::clicked, this,
          &MainWindow::OnStopClicked);
  connect(prompt_edit_, &EnterSubmitPlainTextEdit::EnterKeyPressed, this,
          &MainWindow::OnSubmit);
  connect(prompt_edit_, &QPlainTextEdit::textChanged, this,
          &MainWindow::UpdatePromptButtons);
  connect(network_manager_, &QNetworkAccessManager::finished, this,
          [this](QNetworkReply *reply) {
            curr_res_ = nullptr;
            UpdatePromptButtons();

            if (reply->error() != QNetworkReply::NoError &&
                reply->error() != QNetworkReply::OperationCanceledError) {
              CreateMessageBlock();
              AppendToMessageBlock("could not connect to llama-server");
              qDebug() << reply->errorString();
            }
            reply->deleteLater();
          });

  QWidget *chat_container{new QWidget};
  chat_container->setMaximumWidth(800);

  QHBoxLayout *layout{new QHBoxLayout};
  layout->addStretch(0);
  layout->addWidget(chat_container, 1);
  layout->addStretch(0);

  QFrame *prompt_container{new QFrame};
  prompt_container->setObjectName("prompt_container");
  prompt_container->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

  QVBoxLayout *chat_col{new QVBoxLayout(chat_container)};
  chat_col->addStretch(0);
  chat_col->addWidget(welcome_message_, 0, Qt::AlignHCenter);
  chat_col->addWidget(output_view_, 1);
  chat_col->addWidget(prompt_container);
  chat_col->addStretch(0);

  QHBoxLayout *prompt_row{new QHBoxLayout(prompt_container)};
  prompt_row->setContentsMargins(8, 8, 8, 8);
  prompt_row->setSpacing(0);
  prompt_row->addWidget(prompt_edit_);
  prompt_row->addWidget(send_button_, 0, Qt::AlignBottom);
  prompt_row->addWidget(stop_button_, 0, Qt::AlignBottom);

  widget->setLayout(layout);

  UpdatePromptButtons();
  setWindowTitle("Lantern");
  resize(1200, 800);
}

void MainWindow::OnSubmit() {
  if (!CanSubmit()) {
    return;
  }
  QString prompt{prompt_edit_->toPlainText()};
  QUrl url("http://localhost:9931/v1/chat/completions");
  QNetworkRequest req(url);
  req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
  QJsonObject user_msg{{"role", "user"}, {"content", prompt}};
  QJsonArray messages{user_msg};
  QJsonObject body{{"messages", messages}, {"stream", true}};
  QNetworkReply *res =
      network_manager_->post(req, QJsonDocument(body).toJson());
  curr_res_ = res;

  if (output_view_->document()->isEmpty()) {
    output_view_->setVisible(true);
    welcome_message_->setVisible(false);
  }

  CreateMessageBlock(Qt::AlignRight);
  AppendToMessageBlock(prompt);

  CreateMessageBlock();
  connect(res, &QNetworkReply::readyRead, this,
          [this, res, buffer = QByteArray()]() mutable {
            buffer += res->readAll();
            int pos;
            while (((pos = buffer.indexOf("\n\n")) != -1)) {
              QByteArray line = buffer.left(pos);
              buffer.remove(0, pos + 2);
              if (!line.startsWith(kPrefix)) {
                continue;
              }
              line = line.sliced(kPrefix.size());
              if (line == "[DONE]") {
                continue;
              }
              QJsonObject parsed_line = QJsonDocument::fromJson(line).object();
              QString parsed_content = parsed_line["choices"]
                                           .toArray()
                                           .at(0)
                                           .toObject()["delta"]
                                           .toObject()["content"]
                                           .toString();
              if (parsed_content.isEmpty()) {
                continue;
              }
              AppendToMessageBlock(parsed_content);
            }
          });

  UpdatePromptButtons();
  prompt_edit_->clear();
}

void MainWindow::OnStopClicked() {
  if (curr_res_) {
    curr_res_->abort();
    CreateMessageBlock();
    AppendToMessageBlock("You stopped the response.");
  }
}

void MainWindow::CreateMessageBlock(Qt::Alignment alignment) {
  QTextCursor cursor(output_view_->document());
  QTextBlockFormat block_format;
  block_format.setAlignment(alignment);
  cursor.movePosition(QTextCursor::End);
  if (output_view_->document()->isEmpty()) {
    cursor.setBlockFormat(block_format);
  } else {
    cursor.insertBlock(block_format);
  }
}

void MainWindow::AppendToMessageBlock(const QString &text) {
  QTextCursor cursor(output_view_->document());
  QScrollBar *scroll_bar = output_view_->verticalScrollBar();
  bool at_bottom = scroll_bar->value() >= scroll_bar->maximum() - 40;
  cursor.movePosition(QTextCursor::End);
  cursor.insertText(text);
  if (at_bottom) {
    scroll_bar->setValue(scroll_bar->maximum());
  }
}

void MainWindow::UpdatePromptButtons() {
  send_button_->setVisible(curr_res_ == nullptr);
  send_button_->setEnabled(CanSubmit());
  stop_button_->setVisible(curr_res_ != nullptr);
}

bool MainWindow::CanSubmit() const {
  QString prompt{prompt_edit_->toPlainText()};
  return curr_res_ == nullptr && !prompt.trimmed().isEmpty();
}
