#include "message.h"
#include <QString>
#include <format>
#include <optional>
#include <stdexcept>
#include <utility>

Message::Message(Role role, QString content, std::optional<qint64> id)
    : role_{role}, content_{std::move(content)}, id_{id} {}

QString role::ToString(Role role) {
  switch (role) {
  case Role::kUser:
    return "user";
  case Role::kAssistant:
    return "assistant";
  case Role::kSystem:
    return "system";
  }
  std::unreachable();
}

Role role::FromString(const QString &role) {
  if (role == "user") {
    return Role::kUser;
  }
  if (role == "assistant") {
    return Role::kAssistant;
  }
  if (role == "system") {
    return Role::kSystem;
  }
  throw std::invalid_argument(
      std::format("invalid role: {}", role.toStdString()));
}
