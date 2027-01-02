#include "menu/MenuState.hpp"

#include <algorithm>
#include <format>
#include <string>

#include "console/Color.hpp"
#include "console/Console.hpp"

namespace devkit::Menu {

int VisibleRows(int terminalHeight, int total) {
  int rows = terminalHeight - RESERVED_ROWS;
  if (rows < 1) {
    rows = 1;
  }
  if (rows > total) {
    rows = total;
  }
  return rows;
}

void TruncateToWidth(std::string& line, int maxWidth) {
  if (maxWidth <= 0) {
    line.clear();
    return;
  }
  if (Console::GetTerminalLength(line) <= maxWidth) {
    return;
  }
  size_t cut = line.size();
  size_t i = 0;
  int visible = 0;
  while (i < line.size()) {
    if (line[i] == '\033' && i + 1 < line.size() && line[i + 1] == '[') {
      // Пропускаем escape-последовательность, как в GetTerminalLength.
      i += 2;
      while (i < line.size() && !std::isalpha(static_cast<unsigned char>(line[i]))) {
        ++i;
      }
      if (i < line.size()) {
        ++i;
      }
      continue;
    }
    if (visible >= maxWidth - 1) {
      cut = i;
      break;
    }
    size_t charLen = 1;
    unsigned char c = static_cast<unsigned char>(line[i]);
    if (c >= 0xF0 && c < 0xF8) {
      charLen = 4;
    } else if (c >= 0xE0 && c < 0xF0) {
      charLen = 3;
    } else if (c >= 0xC0 && c < 0xE0) {
      charLen = 2;
    }
    if (i + charLen > line.size()) {
      charLen = 1;
    }
    i += charLen;
    ++visible;
  }
  line.resize(cut);
  line += "…";
  line += Console::Color::RESET;
}

MenuCommand MenuState::HandleKey(MenuKey key, const std::function<void()>& rebuild) {
  switch (key) {
    case MenuKey::Escape:
    case MenuKey::Quit:
    case MenuKey::Exit:
      return MenuCommand::Quit;

    case MenuKey::Up:
      MoveCursor(-1);
      return MenuCommand::None;

    case MenuKey::Down:
      MoveCursor(1);
      return MenuCommand::None;

    case MenuKey::AltUp:
      MoveCursor(-ALT_JUMP);
      return MenuCommand::None;

    case MenuKey::AltDown:
      MoveCursor(ALT_JUMP);
      return MenuCommand::None;

    case MenuKey::PageUp:
      MoveCursorPage(-1, Rows());
      return MenuCommand::None;

    case MenuKey::PageDown:
      MoveCursorPage(1, Rows());
      return MenuCommand::None;

    case MenuKey::Home:
      GoToEdge(0);
      return MenuCommand::None;

    case MenuKey::End:
      GoToEdge(static_cast<int>(items.size()) - 1);
      return MenuCommand::None;

    case MenuKey::Right:
      SelectAtCursor();
      return MenuCommand::None;

    case MenuKey::Left:
      UnselectAtCursor();
      return MenuCommand::None;

    case MenuKey::Space:
      ToggleAtCursor();
      return MenuCommand::None;

    case MenuKey::Resize:
      return MenuCommand::None;

    case MenuKey::Refresh: {
      rebuild();
      refreshedTimes++;
      if (refreshedTimes > 1) {
        notice = std::format("menu refreshed (x{})", refreshedTimes);
      } else {
        notice = "menu refreshed";
      }
      ClampState();
      return MenuCommand::None;
    }

    case MenuKey::Enter: {
      std::vector<int> indices = BuildSelection();
      if (indices.empty()) {
        notice = "nothing to run";
        return MenuCommand::None;
      }
      runIndices = std::move(indices);
      return MenuCommand::Run;
    }

    case MenuKey::None:
    default:
      return MenuCommand::None;
  }
}

void MenuState::Render(std::ostream& out) {
  // Минус колонка запаса: многие терминалы переводят строку, если символ
  // попадает в последнюю колонку ширины.
  int maxLineWidth = std::max(1, width - 1);

  int total = static_cast<int>(items.size());
  if (cursor < 0) {
    cursor = 0;
  }
  if (cursor > total - 1) {
    cursor = total - 1;
  }

  int rows = VisibleRows(height, total);
  ScrollWindow(total, rows);

  int end = offset + rows;
  if (end > total) {
    end = total;
  }

  auto numbers = SelectionNumbers();
  int numWidth = static_cast<int>(std::to_string(numbers.size()).size());
  for (int pos = offset; pos < end; ++pos) {
    const MenuItem& item = items[pos];

    bool isCursor = pos == cursor;
    auto it = numbers.find(pos);
    bool isSelected = it != numbers.end();

    std::string cursorMark = isCursor ? Console::Color::Cyan("●") : " ";

    std::string box;
    if (isSelected) {
      std::string number = std::to_string(it->second);
      box = Console::Color::Cyan(std::string(static_cast<size_t>(numWidth) - number.size() + 1, ' ') + number);
    }

    std::string name = isSelected ? Console::Color::Cyan(item.title) : item.title;

    std::string line = cursorMark + box + " " + name + " " + Console::Color::Gray(item.description);
    TruncateToWidth(line, maxLineWidth);
    out << line << ERASE_LINE_SEQ << MENU_EOL;
  }

  if (total == 0) {
    out << "  no items" << ERASE_LINE_SEQ << MENU_EOL;
  }

  if (!notice.empty()) {
    std::string noticeLine = Console::Color::Gray(notice);
    TruncateToWidth(noticeLine, maxLineWidth);
    out << noticeLine << ERASE_LINE_SEQ << MENU_EOL;
  }
  std::string help = Console::Color::Gray("↑/↓ move · space/←/→ select · enter run · r refresh · q quit");
  TruncateToWidth(help, maxLineWidth);
  out << help << ERASE_LINE_SEQ << MENU_EOL;
}

}  // namespace devkit::Menu
