#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>
#include <cstddef>
#include <deque>
#include <vector>

#include "SongBar.h"
#include "miniaudio.h"

constexpr float volCurve = 0.7F;
constexpr int amtSongsInRecent = 10;

namespace Ui {
class MainWindow;
}

enum class SortMode { DEFAULT, TITLE, ARTIST, LEN };

struct Song {
  std::size_t id{};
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
  void updateSong(std::size_t id, const QString& title, const QString& artist);
  void changeVolume(float volume);
  void nextSong();
  void pauseSong();
  void sort(SortMode mode);
  void addSong(QString title, QString artist, QString songFile, std::size_t id);
  void showSongContextMenu(const QPoint& pos);

  void saveSongs() const;
  void loadSongs();

  Song* getSong(std::size_t id);
  std::size_t getLastId() const;

 private:
  Ui::MainWindow* ui;
  ma_engine engine{};
  SongBar* songBar = new SongBar(this);
  QTimer* posTimer = nullptr;
  size_t playingSongId{};

  bool isPlaying = false;
  SortMode currMode{};
  ma_sound currentSong{};
  std::vector<Song> songs{};
  std::vector<std::size_t> order{};
  std::deque<std::size_t> recentSongs{};
};

#endif  // MAINWINDOW_H
