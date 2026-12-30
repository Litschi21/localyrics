#include "SongWidget.h"

#include <string>

#include "ui_SongWidget.h"

void SongWidget::setNum(QString num) {
  ui->songNum->setText(num);

  std::string exampleStr = std::string(num.size(), '0');
  ui->songWidgetLayout->activate();
  int width = ui->songNum->fontMetrics().horizontalAdvance(QString::fromStdString(exampleStr));
  ui->songNum->setFixedWidth(width + 10);
}

QString SongWidget::getTitle() const { return ui->titleLabel->text(); }

QString SongWidget::getArtist() const { return ui->artistLabel->text(); }

void SongWidget::setTitle(QString title) { ui->titleLabel->setText(title); }

void SongWidget::setArtist(QString artist) { ui->artistLabel->setText(artist); }

SongWidget::SongWidget(QWidget* parent) : QWidget(parent), ui(new Ui::SongWidget) {
  ui->setupUi(this);
}

SongWidget::~SongWidget() { delete ui; }
