#include "MainWindow.h"

#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QRandomGenerator>
#include <QStandardPaths>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numeric>

#include "AddSongDialog.h"
#include "SongBar.h"
#include "SongWidget.h"
#include "miniaudio.h"
#include "ui_MainWindow.h"

static QString libraryPath() {
  const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
  QDir().mkpath(dir);
  return dir + "/songs.json";
}

void MainWindow::saveSongs() const {
  QJsonArray arr;
  arr.append(QJsonObject{{"mode", static_cast<int>(currMode)}});
  for (const Song& s : songs) {
    arr.append(QJsonObject{{"id", static_cast<qint64>(s.id)},
                           {"title", s.title},
                           {"artist", s.artist},
                           {"file", s.songFile}});
  }

  QFile f(libraryPath());
  if (f.open(QIODevice::WriteOnly)) { f.write(QJsonDocument(arr).toJson()); }
}

void MainWindow::loadSongs() {
  QFile f(libraryPath());
  if (!f.open(QIODevice::ReadOnly)) { return; }

  std::size_t altId{};
  for (const QJsonValue& v : QJsonDocument::fromJson(f.readAll()).array()) {
    const QJsonObject o = v.toObject();
    if (altId == 0 && o.contains("mode")) {
      currMode = static_cast<SortMode>(o["mode"].toInteger());
      continue;
    }

    std::size_t id =
        (o.contains("id") ? static_cast<std::size_t>(o.value("id").toInteger()) : altId);

    this->addSong(o["title"].toString(), o["artist"].toString(), o["file"].toString(), id);
    ++altId;
  }

  order.resize(songs.size());
  std::iota(order.begin(), order.end(), 0);
  sort(currMode);
}

void MainWindow::startSong(std::size_t id) {
  currentId = id;
  if (isPlaying) {
    ma_sound_uninit(&currentSong);
    isPlaying = false;
  }

  const Song* song = &songs[order[id]];
  ma_result res = ma_sound_init_from_file(&engine, song->songFile.toStdString().c_str(), 0, nullptr,
                                          nullptr, &currentSong);

  if (res == MA_SUCCESS) {
    ma_sound_start(&currentSong);
    isPlaying = true;

    songBar->setPlaying(true);
    songBar->setText(song->title, song->artist);

    this->setWindowTitle("Localyrics - " + song->title);

    float length{};
    ma_sound_get_length_in_seconds(&currentSong, &length);
    songBar->setLength(length);
  } else {
    QMessageBox::critical(this, "Song Error", "Failed to start song");
  }
}

void MainWindow::sort(SortMode mode) {
  switch (mode) {
    case SortMode::DEFAULT:
      std::iota(order.begin(), order.end(), 0);
      break;
    case SortMode::TITLE:
      std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
        return songs[a].title.compare(songs[b].title, Qt::CaseInsensitive) < 0;
      });
      break;
    case SortMode::ARTIST:
      std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
        return songs[a].artist.compare(songs[b].artist, Qt::CaseInsensitive) < 0;
      });
      break;
    default:
      throw std::invalid_argument("Invalid sort mode");
  }

  QHash<qulonglong, QListWidgetItem*> itemById;
  itemById.reserve(ui->songListWidget->count());
  for (int i{}; i < ui->songListWidget->count(); ++i) {
    QListWidgetItem* item = ui->songListWidget->item(i);
    itemById.insert(item->data(Qt::UserRole).toULongLong(), item);
  }

  ui->songListWidget->setUpdatesEnabled(false);
  const QSignalBlocker blocker(ui->songListWidget);

  for (std::size_t i{}; i < order.size(); ++i) {
    const Song& song = songs[order[i]];
    QListWidgetItem* item = itemById.value(song.id, nullptr);
    if (!item) { continue; }

    const int currRow = ui->songListWidget->row(item);
    const int targetRow = static_cast<int>(i);

    if (currRow != targetRow) {
      ui->songListWidget->takeItem(currRow);
      ui->songListWidget->insertItem(targetRow, item);
    }

    auto* songWidget = qobject_cast<SongWidget*>(ui->songListWidget->itemWidget(item));
    if (!songWidget) { songWidget = new SongWidget(ui->songListWidget); }

    songWidget->setNum(QString::number(i + 1));
    songWidget->setTitle(song.title);
    songWidget->setArtist(song.artist);
    item->setSizeHint(songWidget->sizeHint());

    ui->songListWidget->setItemWidget(item, songWidget);
  }

  ui->songListWidget->setUpdatesEnabled(true);
}

void MainWindow::addSong(QString title, QString artist, QString songFile, std::size_t id) {
  Song song = Song(id, title, artist, songFile);
  songs.emplace_back(song);
  order.emplace_back(songs.size() - 1);

  auto* songWidget = new SongWidget(this);
  songWidget->setNum(QString::number(ui->songListWidget->count() + 1));
  songWidget->setTitle(title);
  songWidget->setArtist(artist);

  auto* songItem = new QListWidgetItem;
  songItem->setSizeHint(songWidget->sizeHint());
  songItem->setData(Qt::UserRole, static_cast<qulonglong>(song.id));

  ui->songListWidget->addItem(songItem);
  ui->songListWidget->setItemWidget(songItem, songWidget);

  saveSongs();
}

void MainWindow::deleteSong() {
  QList<QListWidgetItem*> selectedItems = ui->songListWidget->selectedItems();
  if (selectedItems.empty()) { return; }

  auto* selected = selectedItems.first();
  const int deletionRow = ui->songListWidget->row(selected);
  const std::size_t id = selected->data(Qt::UserRole).toULongLong();

  if (Song* song = getSong(id)) {
    const std::size_t deletionSongIdx = static_cast<std::size_t>(song - songs.data());
    songs.erase(songs.begin() + deletionSongIdx);

    if (static_cast<std::size_t>(deletionRow) < currentId) { --currentId; }
  }

  delete selected;

  order.resize(songs.size());
  std::iota(order.begin(), order.end(), 0);
  sort(currMode);

  saveSongs();
}

void MainWindow::updateSong(std::size_t id, const QString& title, const QString& artist) {
  Song* song = getSong(id);
  if (!song) {
    QMessageBox::critical(this, "Song Error", "Could not get song by id");
    return;
  }

  song->title = title;
  song->artist = artist;

  for (int i{}; i < ui->songListWidget->count(); ++i) {
    QListWidgetItem* item = ui->songListWidget->item(i);
    if (item && item->data(Qt::UserRole).toULongLong() == id) {
      if (auto* widget = qobject_cast<SongWidget*>(ui->songListWidget->itemWidget(item))) {
        widget->setTitle(title);
        widget->setArtist(artist);
      }

      break;
    }
  }

  if (isPlaying) { songBar->setText(title, artist); }
  saveSongs();
}

void MainWindow::changeVolume(float volume) {
  ma_engine_set_volume(&engine, std::pow(volume / 100.0F, volCurve));
}

void MainWindow::nextSong() {
  if (songs.empty()) { return; }

  std::size_t next;
  do {
    next = QRandomGenerator::global()->bounded(static_cast<quint32>(songs.size()));
  } while (!recentSongs.empty() &&
           std::find(recentSongs.begin(), recentSongs.end(), next) != recentSongs.end());

  if (recentSongs.size() >= amtSongsInRecent || recentSongs.size() >= songs.size() - 1) {
    recentSongs.pop_back();
  }

  recentSongs.push_front(next);
  startSong(next);
}

void MainWindow::pauseSong() {
  songBar->setPlaying(false);
  emit songBar->playToggled(false);
}

void MainWindow::showSongContextMenu(const QPoint& pos) {
  QMenu songContextMenu(this);
  const bool hasSelection = !ui->songListWidget->selectedItems().empty();
  songContextMenu.setStyleSheet("background-color: #1C1F22; color: white;");

  songContextMenu.addAction("Add Song", this, [this] {
    auto* dialog = new AddSongDialog(this, this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->show();
  });

  auto* editSongAction = new QAction(this);
  editSongAction->setText("Edit Song");
  editSongAction->setEnabled(hasSelection);
  connect(editSongAction, &QAction::triggered, this, [this] {
    const std::size_t id = ui->songListWidget->item(ui->songListWidget->currentRow())
                               ->data(Qt::UserRole)
                               .toULongLong();

    Song* song = getSong(id);
    if (!song) { return; }

    auto* dialog = new AddSongDialog(this, this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->editExisting(id, song->title, song->artist);
    dialog->show();
  });
  songContextMenu.addAction(editSongAction);

  songContextMenu.addAction("Import Multiple Files", this, [this] {
    const QStringList files = QFileDialog::getOpenFileNames(
        this, "Import Songs", "", "MP3, FLAC, or WAV Files (*.mp3 *.flac *.wav)");
    for (const QString& f : files)
      addSong(QFileInfo(f).completeBaseName(), "Unknown artist", f, getLastId() + 1);
  });

  auto* deleteSongAction = new QAction(this);
  deleteSongAction->setText("Delete Song");
  connect(deleteSongAction, &QAction::triggered, this, [this] { deleteSong(); });
  deleteSongAction->setEnabled(!ui->songListWidget->selectedItems().empty());

  songContextMenu.addAction(deleteSongAction);
  songContextMenu.exec(mapToGlobal(pos));
}

void MainWindow::searchTextChanged(const QString& query) {
  const QString q = query.trimmed().toLower();

  for (int i{}; i < ui->songListWidget->count(); ++i) {
    auto* item = ui->songListWidget->item(i);
    auto* widget = qobject_cast<SongWidget*>(ui->songListWidget->itemWidget(item));

    if (widget) {
      const QString title = widget->getTitle().toLower();
      const QString artist = widget->getArtist().toLower();
      item->setHidden(!(title.contains(q) || artist.contains(q)));
    }
  }
}

Song* MainWindow::getSong(std::size_t id) {
  auto it = std::find_if(songs.begin(), songs.end(), [id](const Song& s) { return s.id == id; });
  return (it != songs.end() ? &(*it) : nullptr);
}

std::size_t MainWindow::getLastId() const {
  std::size_t lastId{};
  for (const auto& s : songs) {
    if (s.id > lastId) { lastId = s.id; }
  }

  return lastId;
}

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent), ui(new Ui::MainWindow) {
  ui->setupUi(this);
  this->setWindowIcon(QIcon(":/localyrics.svg"));

  auto* searchBar = new QLineEdit(this);
  searchBar->setPlaceholderText("Search a song");
  searchBar->addAction(QIcon(":/Search.svg"), QLineEdit::ActionPosition::TrailingPosition);
  searchBar->setFixedSize(400, 35);
  searchBar->setWindowFlags(Qt::FramelessWindowHint | Qt::Widget);
  searchBar->setStyleSheet("background-color: #1a1a1a; color: white;");

  searchBar->setGeometry((width() - searchBar->width()) / 2, 10, searchBar->width(),
                         searchBar->height());
  connect(searchBar, &QLineEdit::textChanged, this, &MainWindow::searchTextChanged);

  auto* sortBtn = new QPushButton(this);
  sortBtn->setIcon(QIcon(":/Sort.svg"));
  sortBtn->setFixedSize(35, 35);
  sortBtn->setStyleSheet("background-color: #141618;");
  sortBtn->setGeometry((width() + searchBar->width()) / 2, 10, sortBtn->width(), sortBtn->height());
  connect(sortBtn, &QPushButton::clicked, this, [this]() {
    currMode =
        static_cast<SortMode>((static_cast<int>(currMode) + 1) % static_cast<int>(SortMode::LEN));
    sort(currMode);
  });

  ui->homeLayout->addWidget(songBar);
  connect(songBar, &SongBar::playToggled, this, [this](bool playing) {
    if (!isPlaying) { return; }

    if (playing) {
      ma_sound_start(&currentSong);
    } else {
      ma_sound_stop(&currentSong);
    }
  });

  this->setContextMenuPolicy(Qt::CustomContextMenu);
  connect(this, &QListWidget::customContextMenuRequested, this, &MainWindow::showSongContextMenu);

  connect(ui->songListWidget, &QListWidget::itemDoubleClicked, this,
          [this](QListWidgetItem* item) { MainWindow::startSong(ui->songListWidget->row(item)); });

  connect(songBar, &SongBar::volumeChanged, this,
          [this](int volume) { changeVolume(static_cast<float>(volume)); });

  connect(songBar, &SongBar::muteToggled, this,
          [this](bool muted) { changeVolume(muted ? 0.f : songBar->volume()); });

  posTimer = new QTimer(this);
  connect(posTimer, &QTimer::timeout, this, [this] {
    if (!isPlaying) { return; }

    float curr{};
    float length{};
    ma_sound_get_cursor_in_seconds(&currentSong, &curr);
    ma_sound_get_length_in_seconds(&currentSong, &length);
    songBar->setProgress(curr, length);
    songBar->setTimeProgress(curr);

    if (!ma_sound_at_end(&currentSong)) { return; }
    if (songBar->repeatOne() || songs.size() <= 1) {
      startSong(currentId);
    } else {
      nextSong();
    }
  });
  posTimer->start(250);

  connect(songBar, &SongBar::sliderMoved, this, [this](float seconds) {
    if (!isPlaying) { return; }

    ma_uint32 sampleRate{};
    ma_sound_get_data_format(&currentSong, nullptr, nullptr, &sampleRate, nullptr, 0);
    ma_sound_seek_to_pcm_frame(&currentSong, static_cast<ma_uint64>(seconds * sampleRate));
  });

  connect(songBar, &SongBar::nextClicked, this, [this] { nextSong(); });

  if (ma_engine_init(nullptr, &engine) != MA_SUCCESS) {
    QMessageBox::critical(this, "Audio Engine Error", "Failed to initialized Audio Engine");
    QMetaObject::invokeMethod(qApp, &QCoreApplication::quit, Qt::QueuedConnection);
    return;
  }

  loadSongs();
  nextSong();
  pauseSong();
}

MainWindow::~MainWindow() {
  if (isPlaying) { ma_sound_uninit(&currentSong); }
  ma_engine_uninit(&engine);
  saveSongs();
  delete ui;
}
