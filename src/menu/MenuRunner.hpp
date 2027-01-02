#pragma once

#include <functional>
#include <vector>

#include "menu/MenuItem.hpp"

namespace devkit {

class ApplicationContext;
class IMenuInput;
struct Runtime;

}  // namespace devkit

namespace devkit::Menu {

using MenuBuilderFn = std::function<void(std::vector<MenuItem>&)>;

// Показ интерактивного меню поверх порта IMenuInput. Бывшая свободная функция
// Menu::Show.
class MenuRunner {
 public:
  MenuRunner(IMenuInput& menuInput, ApplicationContext& appContext, Runtime& runtime);

  // Возвращает true, если что-то выбрано в меню.
  // Навигация: стрелки вверх/вниз — курсор, Alt+стрелки вверх/вниз — курсор
  // на ALT_JUMP пунктов (с заворотом), колесо мыши — как стрелки (alt+колесо —
  // как alt+стрелки), PgUp/PgDn — курсор на экран
  // (размер экрана зависит от высоты терминала; если весь список умещается в
  // один экран, PgDn/PgUp работают как End/Home), Home/End — начало/конец
  // списка, вправо — отметить, влево — снять
  // отметку, enter — запустить отмеченные в порядке выбора (или текущий пункт,
  // если не отмечено ничего), r — перестроить меню, esc/q — выход.
  // ioCursor — позиция курсора между отрисовками: стартовое значение задаёт
  // начальную позицию, при выходе записывается итоговая (Render выполняет
  // клампинг в пределы нового списка).
  bool Show(const MenuBuilderFn& buildMenu, int& ioCursor);

 private:
  IMenuInput& menuInput;
  ApplicationContext& appContext;
  Runtime& runtime;
};

}  // namespace devkit::Menu
