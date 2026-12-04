/*
 * This file is part of Crystal Dock.
 * Copyright (C) 2025 Viet Dang (dangvd@gmail.com)
 *
 * Crystal Dock is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * Crystal Dock is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with Crystal Dock.  If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef CRYSTAL_DOCK_BATTERY_INDICATOR_H_
#define CRYSTAL_DOCK_BATTERY_INDICATOR_H_

#include "icon_based_dock_item.h"

#include <QMouseEvent>
#include <QVariantMap>

namespace crystaldock {

// A battery indicator that integrates with upower.
class BatteryIndicator : public QObject, public IconBasedDockItem {
  Q_OBJECT

 public:
  BatteryIndicator(DockPanel* parent, MultiDockModel* model, Qt::Orientation orientation,
                   int minSize, int maxSize);
  ~BatteryIndicator() override = default;

  void mousePressEvent(QMouseEvent* e) override;
  QString getLabel() const override;
  bool beforeTask(const QString& program) override { return false; }

  static QString getBatteryDevice();

 public slots:
  void selectBattery();
  void propertiesChanged(const QString& interface, const QVariantMap& changed,
                         const QStringList& invalidated);

 private:
  static constexpr char kCommand[] = "upower";
  static constexpr char kLabel[] = "Battery Indicator";
  static constexpr char kIcon[] = "battery";
  void refreshBatteryInfo();

  // Creates the context menu.
  void createMenu();

  void updateUi();

  QString batteryDevice_;
  int batteryLevel_ = 0;  // in percentage.
  bool isCharging_ = false;

  // Right-click context menu.
  QMenu contextMenu_;
};

}  // namespace crystaldock

#endif  // CRYSTAL_DOCK_BATTERY_INDICATOR_H_
