#include <algorithm>
#include <cctype>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include <format>
#include <functional>

#include "ApplicationContext.hpp"
#include "Pipeline.hpp"
#include "console/Color.hpp"
#include "console/Console.hpp"
#include "menu/MenuItem.hpp"
#include "menu/MenuState.hpp"
#include "platform/MenuInput.hpp"

using namespace devkit::Menu;

namespace devkit::Menu {

namespace {

// CursorRestorer прячет текстовый курсор терминала на время показа меню и
// возвращает его на всех выходах, иначе шелл остался бы с невидимым курсором.
class CursorRestorer {
 public:
  CursorRestorer() { std::cout << HIDE_CURSOR_SEQ << std::flush; }
  ~CursorRestorer() { std::cout << SHOW_CURSOR_SEQ << std::flush; }

  CursorRestorer(const CursorRestorer&) = delete;
  CursorRestorer& operator=(const CursorRestorer&) = delete;
};

inline void FrameHome() { std::cout << HOME_SEQ; }

inline void FrameEnd() { std::cout << ERASE_BELOW_SEQ << std::flush; }

// ClearFrame стирает видимую область без скролла: возврат в начало экрана и
// стирание вниз. Не создаёт записей в scrollback, в отличие от ESC[2J.
inline void ClearFrame() {
  FrameHome();
  FrameEnd();
}

}  // namespace

// Возвращает true, если что-то выбрано в меню.
// Навигация: стрелки вверх/вниз — курсор, PgUp/PgDn — курсор на экран
// (размер экрана зависит от высоты терминала; если весь список умещается в
// один экран, PgDn/PgUp работают как End/Home), Home/End — начало/конец
// списка, вправо — отметить, влево — снять
// отметку, enter — запустить отмеченные в порядке выбора (или текущий пункт,
// если не отмечено ничего), r — перестроить меню, esc/q — выход.
// ioCursor — позиция курсора между отрисовками: стартовое значение задаёт
// начальную позицию, при выходе записывается итоговая (Render выполняет
// клампинг в пределы нового списка).
bool Show(const std::function<void(std::vector<MenuItem>&)>& buildMenu,
          ApplicationContext& appContext,
          Runtime& runtime,
          int& ioCursor) {
  if (!MenuInput::IsInteractiveTerminal()) {
    throw std::runtime_error("Menu requires an interactive terminal");
  }

  std::vector<MenuItem> items;
  buildMenu(items);

  MenuState state(items, ioCursor);
  bool anySelected = false;

  {
    MenuInput::RawMode rawGuard;
    CursorRestorer cursorRestorer;

    auto render = [&]() {
      auto bounds = Console::GetConsoleBounds();
      state.width = bounds.first;
      state.height = bounds.second;
      FrameHome();
      state.Render(std::cout);
      FrameEnd();
    };

    Console::ClearScreen();  // один раз при входе: содержимое шелла уезжает в scrollback
    render();

    while (true) {
      MenuKey key = MenuInput::ReadKey();
      MenuCommand command = state.HandleKey(key, [&]() { buildMenu(items); });
      switch (command) {
        case MenuCommand::Quit:
          ioCursor = state.cursor;
          return anySelected;

        case MenuCommand::Run: {
          ClearFrame();
          rawGuard.Restore();
          std::cout << SHOW_CURSOR_SEQ << std::flush;
          anySelected = true;
          ioCursor = state.cursor;

          Pipeline pipeline(appContext, runtime);
          bool correctPipeline = true;
          for (int idx : state.runIndices) {
            const MenuItem& item = items[idx];
            try {
              item.pipelineAction(appContext, pipeline);
            } catch (const std::exception& e) {
              Info("-- Incorrect pipeline: {}", e.what());
              correctPipeline = false;
            }
          }
          if (correctPipeline) {
            try {
              pipeline.Execute();
            } catch (const std::exception& e) {
              Info("{}: {}", Color::Red("Error"), e.what());
              return true;
            }
          }
          return true;
        }

        case MenuCommand::None:
        default:
          render();
          break;
      }
    }
  }
}

}  // namespace devkit::Menu
