#include "questionnaire-dialog.h"
#include "presets.h"
#include <QButtonGroup>
#include <QDialogButtonBox>
#include <QFontDatabase>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QString>
#include <QVBoxLayout>
#include <cstdint>
#include <utility>

namespace {
// Adds a radio button to the group and the layout. `id` is the answer's enum
// value, so checkedId() can be cast straight back to the enum.
void AddOption(QButtonGroup *group, QVBoxLayout *layout, const QString &text,
               int id) {
  QRadioButton *button{new QRadioButton(text)};
  group->addButton(button, id);
  layout->addWidget(button);
}
} // namespace

QuestionnaireDialog::QuestionnaireDialog(std::uint64_t ram_bytes,
                                         QWidget *parent)
    : QDialog(parent), ram_bytes_{ram_bytes} {
  using presets::Style;
  using presets::Use;

  setWindowTitle("Help me pick a model");
  setMinimumWidth(600);

  QVBoxLayout *layout{new QVBoxLayout(this)};

  use_group_ = new QButtonGroup(this);
  layout->addWidget(new QLabel("What will you use it for?"));
  AddOption(use_group_, layout, "Homework help",
            std::to_underlying(Use::kHomework));
  AddOption(use_group_, layout, "Writing", std::to_underlying(Use::kWriting));
  AddOption(use_group_, layout, "Coding", std::to_underlying(Use::kCoding));
  AddOption(use_group_, layout, "General questions",
            std::to_underlying(Use::kGeneral));

  layout->addSpacing(12);
  style_group_ = new QButtonGroup(this);
  layout->addWidget(
      new QLabel("Do you want answers to be more predictable or more creative?"));
  AddOption(style_group_, layout, "Predictable",
            std::to_underlying(Style::kPredictable));
  AddOption(style_group_, layout, "Creative",
            std::to_underlying(Style::kCreative));

  layout->addSpacing(12);
  result_label_ = new QLabel;
  result_label_->setWordWrap(true);
  result_label_->setTextInteractionFlags(Qt::TextSelectableByMouse);
  result_label_->setVisible(false);
  layout->addWidget(result_label_);

  command_edit_ = new QLineEdit;
  command_edit_->setObjectName("command_edit");
  command_edit_->setReadOnly(true);
  command_edit_->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
  command_edit_->setVisible(false);
  layout->addWidget(command_edit_);

  QDialogButtonBox *buttons{new QDialogButtonBox(QDialogButtonBox::Close)};
  recommend_button_ =
      buttons->addButton("Recommend", QDialogButtonBox::ActionRole);
  recommend_button_->setDefault(true);
  layout->addWidget(buttons);

  connect(use_group_, &QButtonGroup::idClicked, this,
          &QuestionnaireDialog::UpdateRecommendButton);
  connect(style_group_, &QButtonGroup::idClicked, this,
          &QuestionnaireDialog::UpdateRecommendButton);
  connect(recommend_button_, &QPushButton::clicked, this,
          &QuestionnaireDialog::OnRecommend);
  connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

  UpdateRecommendButton();
}

void QuestionnaireDialog::UpdateRecommendButton() {
  // checkedId() is -1 until an option in the group is picked
  recommend_button_->setEnabled(use_group_->checkedId() != -1 &&
                                style_group_->checkedId() != -1);
}

void QuestionnaireDialog::OnRecommend() {
  Answers answers{static_cast<presets::Use>(use_group_->checkedId()),
                  static_cast<presets::Style>(style_group_->checkedId())};
  presets::Recommendation rec{
      presets::Recommend(answers.use, answers.style, ram_bytes_)};
  answers_ = answers;

  QString text;
  if (rec.model) {
    text += QString("<b>Recommended: %1</b> (%2 GB)<br>%3<br><br>")
                .arg(rec.model->name)
                .arg(rec.model->size_gb)
                .arg(rec.model->good_at);
  } else {
    text += "<b>No model recommended</b><br><br>";
  }
  text += rec.explanation.toHtmlEscaped();
  text += QString("<br><br><b>Temperature: %1</b><br>Lower gives focused, "
                  "predictable answers. Higher gives more varied, creative "
                  "ones. Lantern now uses this for every reply.")
              .arg(rec.temperature);
  if (rec.model) {
    text += "<br><br>To switch to this model, stop llama-server and run:";
    command_edit_->setText(presets::Command(*rec.model));
    command_edit_->setCursorPosition(0); // show the start of the command
  }
  result_label_->setText(text);
  result_label_->setVisible(true);
  command_edit_->setVisible(rec.model.has_value());
  adjustSize();
}
