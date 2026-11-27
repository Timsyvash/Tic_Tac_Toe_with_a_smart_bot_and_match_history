#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cstdlib>
#include <ctime>
#include <limits>

using namespace std;

struct GameRecord {
  int game_number;
  string mode;
  string result;
  int total_moves;
};

void clearInput() {
  cin.clear();
  cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

int readIntInRange(const string& prompt, int min_val, int max_val) {
  int value;
  cout << prompt;
  while (!(cin >> value) || value < min_val || value > max_val) {
    cout << "Помилка! Введіть число від " << min_val << " до " << max_val << ": ";
    clearInput();
  }
  return value;
}

string sanitizeField(string text) {
  for (char& ch : text) {
    if (ch == '|') {
      ch = '/';
    }
  }
  return text;
}

bool saveHistory(const vector<GameRecord>& history, const string& filename) {
  ofstream out(filename);
  if (!out.is_open()) {
    return false;
  }

  for (const GameRecord& rec : history) {
    out << rec.game_number << "|"
        << sanitizeField(rec.mode) << "|"
        << sanitizeField(rec.result) << "|"
        << rec.total_moves << "\n";
  }

  return true;
}

void updateCountersFromResult(const string& result, int& x_wins, int& o_wins, int& draws) {
  if (result == "Перемога гравця X") {
    ++x_wins;
  } else if (result == "Нічия") {
    ++draws;
  } else {
    ++o_wins;
  }
}

void loadHistory(vector<GameRecord>& history, int& x_wins, int& o_wins, int& draws, const string& filename) {
  history.clear();
  x_wins = 0;
  o_wins = 0;
  draws = 0;

  ifstream in(filename);
  if (!in.is_open()) {
    return;
  }

  string line;
  while (getline(in, line)) {
    if (line.empty()) continue;

    size_t p1 = line.find('|');
    if (p1 == string::npos) continue;
    size_t p2 = line.find('|', p1 + 1);
    if (p2 == string::npos) continue;
    size_t p3 = line.find('|', p2 + 1);
    if (p3 == string::npos) continue;

    string num_str = line.substr(0, p1);
    string mode = line.substr(p1 + 1, p2 - (p1 + 1));
    string result = line.substr(p2 + 1, p3 - (p2 + 1));
    string moves_str = line.substr(p3 + 1);

    if (num_str.empty() || mode.empty() || result.empty() || moves_str.empty()) continue;

    try {
      int game_num = stoi(num_str);
      int moves = stoi(moves_str);
      GameRecord rec{game_num, mode, result, moves};
      history.push_back(rec);
      updateCountersFromResult(result, x_wins, o_wins, draws);
    } catch (...) {
      // Пропускаємо пошкоджені рядки у файлі
      continue;
    }
  }
}

void drawBoard(const vector<char>& board) {
  cout << "\n";
  for (int row = 0; row < 3; ++row) {
    cout << " ";
    for (int col = 0; col < 3; ++col) {
      int idx = row * 3 + col;
      cout << board[idx];
      if (col < 2) cout << " | ";
    }
    cout << "\n";
    if (row < 2) cout << "---+---+---\n";
  }
  cout << "\n";
}

bool checkWin(const vector<char>& board, char player) {
  const int wins[8][3] = {
      {0, 1, 2}, {3, 4, 5}, {6, 7, 8},
      {0, 3, 6}, {1, 4, 7}, {2, 5, 8},
      {0, 4, 8}, {2, 4, 6}
  };

  for (int i = 0; i < 8; ++i) {
    if (board[wins[i][0]] == player &&
        board[wins[i][1]] == player &&
        board[wins[i][2]] == player) {
      return true;
    }
  }
  return false;
}

bool isDraw(const vector<char>& board) {
  for (char cell : board) {
    if (cell != 'X' && cell != 'O') {
      return false;
    }
  }
  return true;
}

bool isCellFree(const vector<char>& board, int idx) {
  return board[idx] != 'X' && board[idx] != 'O';
}

int findWinningMove(vector<char>& board, char player) {
  for (int i = 0; i < 9; ++i) {
    if (isCellFree(board, i)) {
      char backup = board[i];
      board[i] = player;
      bool wins = checkWin(board, player);
      board[i] = backup;
      if (wins) {
        return i;
      }
    }
  }
  return -1;
}

void playerMove(vector<char>& board, char player) {
  while (true) {
    int cell = readIntInRange("Гравець " + string(1, player) + ", оберіть клітинку (1-9): ", 1, 9);
    int idx = cell - 1;
    if (isCellFree(board, idx)) {
      board[idx] = player;
      break;
    }
    cout << "Ця клітинка вже зайнята! Оберіть іншу.\n";
  }
}

void smartBotMove(vector<char>& board, char bot, char human) {
  int chosen = findWinningMove(board, bot);

  if (chosen == -1) {
    chosen = findWinningMove(board, human);
  }

  if (chosen == -1 && isCellFree(board, 4)) {
    chosen = 4;
  }

  if (chosen == -1) {
    vector<int> corners;
    int corner_indices[4] = {0, 2, 6, 8};
    for (int idx : corner_indices) {
      if (isCellFree(board, idx)) {
        corners.push_back(idx);
      }
    }
    if (!corners.empty()) {
      chosen = corners[rand() % corners.size()];
    }
  }

  if (chosen == -1) {
    vector<int> free_cells;
    for (int i = 0; i < 9; ++i) {
      if (isCellFree(board, i)) {
        free_cells.push_back(i);
      }
    }
    if (!free_cells.empty()) {
      chosen = free_cells[rand() % free_cells.size()];
    }
  }

  if (chosen != -1) {
    board[chosen] = bot;
    cout << "Бот (" << bot << ") обрав клітинку " << (chosen + 1) << ".\n";
  }
}

GameRecord playMatch(int game_number, int mode) {
  vector<char> board = {'1', '2', '3', '4', '5', '6', '7', '8', '9'};
  char current_player = 'X';
  int moves = 0;
  string mode_name = (mode == 2) ? "Проти бота" : "Удвох";

  while (true) {
    drawBoard(board);

    if (mode == 2 && current_player == 'O') {
      smartBotMove(board, 'O', 'X');
    } else {
      playerMove(board, current_player);
    }
    ++moves;

    if (checkWin(board, current_player)) {
      drawBoard(board);
      string result_text;
      if (mode == 2 && current_player == 'O') {
        cout << "Бот переміг! Спробуйте взяти реванш.\n";
        result_text = "Перемога Бота (O)";
      } else {
        cout << "Вітаємо! Переміг гравець " << current_player << "!\n";
        result_text = "Перемога гравця " + string(1, current_player);
      }
      return {game_number, mode_name, result_text, moves};
    }

    if (isDraw(board)) {
      drawBoard(board);
      cout << "Нічия! Вільних клітинок більше немає.\n";
      return {game_number, mode_name, "Нічия", moves};
    }

    current_player = (current_player == 'X') ? 'O' : 'X';
  }
}

void showHistory(const vector<GameRecord>& history, int x_wins, int o_wins, int draws) {
  cout << "\n=== Історія партій ===\n";
  if (history.empty()) {
    cout << "Історія поки порожня.\n";
    return;
  }

  cout << "Загальний рахунок: X — " << x_wins
       << " | O / Бот — " << o_wins
       << " | Нічиї — " << draws << "\n\n";

  for (const GameRecord& rec : history) {
    cout << "Партія #" << rec.game_number
         << " [" << rec.mode << "] — "
         << rec.result << " (ходів: " << rec.total_moves << ")\n";
  }
}

int main() {
  srand(static_cast<unsigned int>(time(0)));

  const string filename = "ttt_history.txt";
  vector<GameRecord> history;
  int x_wins = 0;
  int o_wins = 0;
  int draws = 0;

  loadHistory(history, x_wins, o_wins, draws, filename);

  cout << "=== Хрестики-нулики (Tic-Tac-Toe v2.1) ===\n";
  cout << "Завантажено партій з історії: " << history.size() << "\n";

  while (true) {
    cout << "\nГоловне меню:\n";
    cout << "1. Грати удвох\n";
    cout << "2. Грати проти розумного бота\n";
    cout << "3. Показати історію партій та рахунок\n";
    cout << "4. Очистити історію партій\n";
    cout << "0. Вихід\n";

    int choice = readIntInRange("Ваш вибір: ", 0, 4);

    if (choice == 0) {
      saveHistory(history, filename);
      cout << "Історію збережено у " << filename << ". До зустрічі!\n";
      break;
    }

    if (choice == 3) {
      showHistory(history, x_wins, o_wins, draws);
      continue;
    }

    if (choice == 4) {
      history.clear();
      x_wins = 0;
      o_wins = 0;
      draws = 0;
      saveHistory(history, filename);
      cout << "Історію партій очищено.\n";
      continue;
    }

    int next_game_num = history.empty() ? 1 : (history.back().game_number + 1);
    GameRecord record = playMatch(next_game_num, choice);
    history.push_back(record);
    updateCountersFromResult(record.result, x_wins, o_wins, draws);

    if (saveHistory(history, filename)) {
      cout << "Результат збережено у " << filename << ".\n";
    } else {
      cout << "Увага: не вдалося записати файл " << filename << ".\n";
    }
  }

  return 0;
}
