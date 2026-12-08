#include "main-window.h"
#include "enter-submit-plain-text-edit.h"
#include <QByteArray>
#include <QDebug>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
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

MainWindow::MainWindow() {

  QWidget *widget{new QWidget};
  setCentralWidget(widget);

  network_manager_ = new QNetworkAccessManager(this);

  output_view_ = new QTextEdit;
  output_view_->setReadOnly(true);
  prompt_edit_ = new EnterSubmitPlainTextEdit;

  send_button_ = new QPushButton("send");
  send_button_->setEnabled(false);
  stop_button_ = new QPushButton("stop");
  stop_button_->setEnabled(false);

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

  QVBoxLayout *layout{new QVBoxLayout()};
  layout->addWidget(output_view_);
  layout->addWidget(prompt_edit_);
  layout->addWidget(send_button_);
  layout->addWidget(stop_button_);

  widget->setLayout(layout);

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
  send_button_->setEnabled(CanSubmit());
  stop_button_->setEnabled(curr_res_ != nullptr);
}

bool MainWindow::CanSubmit() const {
  QString prompt{prompt_edit_->toPlainText()};
  return curr_res_ == nullptr && !prompt.trimmed().isEmpty();
}
