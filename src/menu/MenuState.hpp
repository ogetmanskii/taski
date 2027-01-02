#pragma once

#include <algorithm>
#include <cctype>
#include <format>
#include <functional>
#include <ostream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "menu/MenuItem.hpp"

namespace devkit::Menu {

// reservedRows — число строк под notice и строку справки, резервируемых вне
// списка, чтобы скользящее окно не выталкивало их за экран.
constexpr int RESERVED_ROWS = 3;

// ALT_JUMP — число пунктов, на которое прыгает курсор по Alt+стрелкам.
constexpr int ALT_JUMP = 5;

// menuEOL завершает строки меню. В raw-режиме вывод не переводит LF в CRLF,
// поэтому без \r каждая следующая строка начинается с той же колонки.
inline constexpr std::string_view MENU_EOL = "\r\n";

// Последовательности перерисовки кадра «на месте» (home + затирание строк и
// хвоста экрана) вместо ESC[2J: полная очистка экрана в VT-терминалах
// сбрасывает старый кадр в scrollback, плодя дубликаты меню в истории.
inline constexpr std::string_view HOME_SEQ = "\033[1;1H";
inline constexpr std::string_view ERASE_BELOW_SEQ = "\033[0J";
inline constexpr std::string_view ERASE_LINE_SEQ = "\033[K";
inline constexpr std::string_view HIDE_CURSOR_SEQ = "\033[?25l";
inline constexpr std::string_view SHOW_CURSOR_SEQ = "\033[?25h";

// Exit — поток ввода закрыт (ReadKey больше не возвращает событий), а не
// клавиша End: End — это переход курсора в конец меню.
enum class MenuKey {
  None,
  Up,
  Down,
  AltUp,    // Up с зажатым Alt — прыжок на ALT_JUMP пунктов вверх
  AltDown,  // Down с зажатым Alt — прыжок на ALT_JUMP пунктов вниз
  Left,
  Right,
  Enter,
  Escape,
  Space,
  Refresh,
  Quit,
  Resize,
  PageUp,
  PageDown,
  Home,
  End,
  Exit,
};

// Результат обработки клавиши состоянием меню.
enum class MenuCommand {
  None,  // перерисовать кадр
  Run,   // запуск RunIndices()
  Quit,  // выйти из меню
};

// VisibleRows возвращает количество строк списка, помещающихся в терминал.
int VisibleRows(int terminalHeight, int total);

// TruncateToWidth обрезает строку так, чтобы её видимая длина (без учета
// ANSI escape-последовательностей, вычисляется Console::GetTerminalLength)
// уместилась в maxWidth колонок. Обрезанная строка помечается многоточием и
// сбросом цвета: срез может приходиться на середину окрашенного сегмента.
void TruncateToWidth(std::string& line, int maxWidth);

// MenuState хранит состояние интерактивного меню: позицию курсора,
// скользящее окно и отмеченные пункты в порядке выбора. Переносимая логика
// меню; ввод/сырой режим терминала — за платформенным seam MenuInput.
struct MenuState {
  const std::vector<MenuItem>& items;
  int cursor = 0;
  int offset = 0;  // первый видимый элемент списка (скользящее окно)
  std::unordered_set<int> selected;
  std::vector<int> selectedOrder;
  std::string notice;
  int width = 80;   // ширина терминала (колонок)
  int height = 25;  // высота терминала (строк)

  std::vector<int> runIndices;  // заполняется при MenuCommand::Run

  explicit MenuState(const std::vector<MenuItem>& items, int cursor = 0) : items(items), cursor(cursor) {}

  int Rows() const { return VisibleRows(height, static_cast<int>(items.size())); }

  // SelectionNumbers возвращает номер запуска (с 1) для каждого выбранного пункта.
  std::unordered_map<int, int> SelectionNumbers() const {
    std::unordered_map<int, int> numbers;
    for (size_t i = 0; i < selectedOrder.size(); ++i) {
      numbers[selectedOrder[i]] = static_cast<int>(i) + 1;
    }
    return numbers;
  }

  void SelectAtCursor() {
    if (!selected.insert(cursor).second) {
      return;
    }
    selectedOrder.push_back(cursor);
  }

  void UnselectAtCursor() {
    if (selected.erase(cursor) == 0) {
      return;
    }
    auto it = std::find(selectedOrder.begin(), selectedOrder.end(), cursor);
    if (it != selectedOrder.end()) {
      selectedOrder.erase(it);
    }
  }

  void ToggleAtCursor() {
    if (selected.count(cursor)) {
      UnselectAtCursor();
    } else {
      SelectAtCursor();
    }
  }

  // MoveCursor с заворотом по кругу. d может превышать размер списка
  // (прыжок Alt+стрелок), поэтому позиция берётся по модулю total.
  void MoveCursor(int d) {
    int total = static_cast<int>(items.size());
    if (total == 0) {
      return;
    }
    int next = (cursor + d) % total;
    if (next < 0) {
      next += total;
    }
    cursor = next;
  }

  // GoToEdge перемещает курсор к началу (pos = 0) или к концу (pos = total-1)
  // списка без заворота.
  void GoToEdge(int pos) {
    int total = static_cast<int>(items.size());
    if (total == 0) {
      return;
    }
    cursor = std::clamp(pos, 0, total - 1);
  }

  // MoveCursorPage перемещает курсор на экран вниз (d > 0) или вверх (d < 0)
  // без заворота. rows — размер экрана из VisibleRows; если весь список
  // умещается в один экран (rows >= total), переход совпадает с End/Home.
  void MoveCursorPage(int d, int rows) {
    int total = static_cast<int>(items.size());
    if (total == 0) {
      return;
    }
    if (rows >= total) {
      cursor = d > 0 ? total - 1 : 0;
      return;
    }
    GoToEdge(cursor + d * rows);
  }

  // ScrollWindow сдвигает окно так, чтобы курсор всегда был видимым.
  void ScrollWindow(int total, int rows) {
    if (rows <= 0) {
      offset = 0;
      return;
    }
    if (cursor < offset) {
      offset = cursor;
    }
    if (cursor >= offset + rows) {
      offset = cursor - rows + 1;
    }
    if (offset < 0) {
      offset = 0;
    }
    int maxOffset = total - rows;
    if (offset > maxOffset) {
      offset = maxOffset;
    }
    if (offset < 0) {
      offset = 0;
    }
  }

  // BuildSelection определяет, какие пункты запускать: отмеченные или пункт
  // под курсором.
  std::vector<int> BuildSelection() const {
    if (!selectedOrder.empty()) {
      return selectedOrder;
    }
    if (cursor >= 0 && cursor < static_cast<int>(items.size())) {
      return {cursor};
    }
    return {};
  }

  // ClampState отбрасывает отмеченные пункты, вышедшие за границы списка
  // после перестроения меню; курсор клампится в Render.
  void ClampState() {
    int total = static_cast<int>(items.size());
    std::vector<int> kept;
    for (int idx : selectedOrder) {
      if (idx >= 0 && idx < total) {
        kept.push_back(idx);
      }
    }
    selectedOrder = std::move(kept);
    selected.clear();
    selected.insert(selectedOrder.begin(), selectedOrder.end());
  }

  // Обрабатывает нажатие. rebuild перестраивает список items (по Refresh).
  MenuCommand HandleKey(MenuKey key, const std::function<void()>& rebuild);

  // Отрисовка содержимого кадра (строки списка, notice, справка) без
  // позиционирующих escape-последовательностей — их печатает вызывающий код.
  void Render(std::ostream& out);

  int RefreshedTimes() const { return refreshedTimes; }

 private:
  int refreshedTimes = 0;
};

}  // namespace devkit::Menu
