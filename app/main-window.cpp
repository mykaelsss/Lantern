#include "main-window.h"
#include <QDebug>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QString>
#include <QUrl>
#include <QVBoxLayout>
#include <QWidget>

MainWindow::MainWindow() {

  QWidget *widget{new QWidget};
  setCentralWidget(widget);

  network_manager_ = new QNetworkAccessManager(this);

  output_view_ = new QPlainTextEdit;
  output_view_->setReadOnly(true);
  prompt_edit_ = new QPlainTextEdit;

  send_button_ = new QPushButton("send");
  send_button_->setEnabled(false);
  stop_button_ = new QPushButton("stop");

  connect(send_button_, &QPushButton::clicked, this,
          &MainWindow::OnSendClicked);
  connect(prompt_edit_, &QPlainTextEdit::textChanged, this,
          &MainWindow::OnPromptChanged);
  connect(network_manager_, &QNetworkAccessManager::finished, this,
          [](QNetworkReply *reply) {
            qDebug() << reply->readAll();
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

void MainWindow::OnSendClicked() {
  QString prompt{prompt_edit_->toPlainText()};
  QUrl url("http://localhost:9931/v1/chat/completions");
  QNetworkRequest req(url);
  req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
  QJsonObject user_msg{{"role", "user"}, {"content", prompt}};
  QJsonArray messages{user_msg};
  QJsonObject body{{"messages", messages}, {"stream", true}};
  QNetworkReply *res =
      network_manager_->post(req, QJsonDocument(body).toJson());
  connect(res, &QNetworkReply::readyRead, this,
          [res]() { qDebug() << res->readAll(); });
  prompt_edit_->clear();
  qDebug() << url;
}

void MainWindow::OnPromptChanged() {
  QString prompt{prompt_edit_->toPlainText()};
  send_button_->setEnabled(!prompt.trimmed().isEmpty());
}
