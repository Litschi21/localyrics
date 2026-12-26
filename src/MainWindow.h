#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>
#include <cstddef>
#include <deque>
#include <vector>

#include "SongBar.h"
#include "miniaudio.h"

#define VOL_CURVE 0.7f
constexpr int amtSongsInRecent = 10;

namespace Ui {
class MainWindow;
}

struct Song {
  QString title{};
  QString artist{};
  QString songFile{};
};

class MainWindow : public QMainWindow {
  Q_OBJECT

 private slots:
  void searchTextChanged(const QString& query);

 public:
  explicit MainWindow(QWidget* parent = nullptr);
  ~MainWindow();

  void startSong(size_t id);
  void deleteSong();
  void updateSong(int row, const QString& title, const QString& artist);
  void changeVolume(float volume);
  void nextSong();
  void pauseSong();
  void addSong(QString title, QString artist, QString songFile);
  void showSongContextMenu(const QPoint& pos);

  void saveSongs() const;
  void loadSongs();

 private:
  Ui::MainWindow* ui;
  ma_engine engine{};
  SongBar* songBar = new SongBar(this);
  QTimer* posTimer = nullptr;
  size_t currentId = 0;

  bool isPlaying = false;
  ma_sound currentSong{};
  std::vector<Song> songs{};
  std::deque<std::size_t> recentSongs{};
};

#endif  // MAINWINDOW_H
