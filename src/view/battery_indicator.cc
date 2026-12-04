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

#include "battery_indicator.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusReply>
#include <QDBusServiceWatcher>
#include <QMessageBox>

#include "dock_panel.h"

#include <utils/command_utils.h>

namespace crystaldock {

namespace {
constexpr auto kService = "org.freedesktop.UPower";
constexpr auto kRoot = "/org/freedesktop/UPower";
constexpr auto kDevice = "org.freedesktop.UPower.Device";
constexpr auto kProperties = "org.freedesktop.DBus.Properties";
}

BatteryIndicator::BatteryIndicator(DockPanel* parent, MultiDockModel* model,
                                   Qt::Orientation orientation, int minSize, int maxSize)
    : IconBasedDockItem(parent, model, kLabel, orientation, kIcon,
                        minSize, maxSize) {
  createMenu();

  auto bus = QDBusConnection::systemBus();
  auto* watcher = new QDBusServiceWatcher(kService, bus,
      QDBusServiceWatcher::WatchForOwnerChange, this);
  connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this, &BatteryIndicator::selectBattery);
  for (const auto* signal : {"DeviceAdded", "DeviceRemoved"}) {
    bus.connect(kService, kRoot, kService, signal, this, SLOT(selectBattery()));
  }
  selectBattery();

  connect(&contextMenu_, &QMenu::aboutToHide, this,
          [this]() {
            parent_->setShowingPopup(false);
          });
}

void BatteryIndicator::mousePressEvent(QMouseEvent* e) {
  if (e->button() == Qt::LeftButton) {
    if (commandExists({kCommand}).isEmpty()) {
      QMessageBox::warning(parent_, "Command not found",
                           QString("Command '") + kCommand + "' not found. This is required by the "
                               + kLabel + " component.");
      return;
    }
  } else if (e->button() == Qt::RightButton) {
    showPopupMenu(&contextMenu_);
  }
}

QString BatteryIndicator::getLabel() const {
  return batteryDevice_.isNull()
      ? kLabel
      : batteryDevice_.isEmpty()
          ? "Battery: Not found"
          : "Battery: " + QString::number(batteryLevel_) + "%"
              + (isCharging_ ? " (charging)" : "");
}

void BatteryIndicator::selectBattery() {
  auto bus = QDBusConnection::systemBus();
  const auto device = getBatteryDevice();
  if (device != batteryDevice_) {
    if (!batteryDevice_.isEmpty()) {
      bus.disconnect(kService, batteryDevice_, kProperties, "PropertiesChanged", this,
                     SLOT(propertiesChanged(QString,QVariantMap,QStringList)));
    }
    if (!device.isEmpty()) {
      bus.connect(kService, device, kProperties, "PropertiesChanged", this,
                  SLOT(propertiesChanged(QString,QVariantMap,QStringList)));
    }
  }
  batteryDevice_ = device;
  refreshBatteryInfo();
}

void BatteryIndicator::propertiesChanged(const QString& interface, const QVariantMap& changed,
                                         const QStringList& invalidated) {
  if (interface == kDevice && (changed.contains("State") || changed.contains("Percentage")
      || invalidated.contains("State") || invalidated.contains("Percentage"))) {
    refreshBatteryInfo();
  }
}

void BatteryIndicator::refreshBatteryInfo() {
  QVariantMap properties;
  if (!batteryDevice_.isEmpty()) {
    auto message = QDBusMessage::createMethodCall(kService, batteryDevice_, kProperties, "GetAll");
    message << QString(kDevice);
    QDBusReply<QVariantMap> reply = QDBusConnection::systemBus().call(message, QDBus::Block, 1000);
    if (!reply.isValid()) { return; }
    properties = reply.value();
  }
  batteryLevel_ = qRound(properties.value("Percentage").toDouble());
  isCharging_ = properties.value("State").toUInt() == 1;
  updateUi();
}

QString BatteryIndicator::getBatteryDevice() {
  const auto message = QDBusMessage::createMethodCall(kService, kRoot, kService, "EnumerateDevices");
  QDBusReply<QList<QDBusObjectPath>> reply = QDBusConnection::systemBus().call(message, QDBus::Block, 1000);
  for (const auto& device : reply.value()) {
    if (device.path().contains("battery", Qt::CaseInsensitive)) { return device.path(); }
  }
  return QString("");
}

void BatteryIndicator::createMenu() {
  contextMenu_.addSection(kLabel);
  contextMenu_.addSeparator();
  parent_->addPanelSettings(&contextMenu_);
}

void BatteryIndicator::updateUi() {
  QString iconName = kIcon;
  if (!batteryDevice_.isEmpty() && batteryLevel_ > 0 && !isCharging_) {
    if (batteryLevel_ < 20) {
      iconName = "battery-low";
    } else if (batteryLevel_ < 40) {
      iconName = "battery-caution";
    }
  }

  if (getIconName() != iconName) { setIconName(iconName); }
  parent_->update();
}

}  // namespace crystaldock
