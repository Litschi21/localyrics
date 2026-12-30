#ifndef ADDSONGDIALOG_H
#define ADDSONGDIALOG_H

#include <QDialog>
#include <cstddef>

#include "MainWindow.h"

namespace Ui {
class AddSongDialog;
}

class AddSongDialog : public QDialog {
  Q_OBJECT

 public:
  explicit AddSongDialog(MainWindow* mainWindow, QWidget* parent = nullptr);
  ~AddSongDialog();

  void chooseFile();
  void editExisting(std::size_t id, const QString& title, const QString& artist);

 private:
  Ui::AddSongDialog* ui;
  MainWindow* mainWin;
  QString songFile{};
  int editId = -1;
};

#endif  // ADDSONGDIALOG_H
