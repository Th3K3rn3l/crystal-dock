/*
 * This file is part of Crystal Dock.
 * Copyright (C) 2022 Viet Dang (dangvd@gmail.com)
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

#include "icon_based_dock_item.h"

#include <QIcon>
#include <QImage>

#include "dock_panel.h"

#include <utils/draw_utils.h>
#include <utils/icon_utils.h>

namespace crystaldock {

IconBasedDockItem::IconBasedDockItem(DockPanel* parent, MultiDockModel* model, const QString& label,
                                     Qt::Orientation orientation, const QString& iconName,
                                     int minSize, int maxSize)
    : DockItem(parent, model, label, orientation, minSize, maxSize) {
  setIconName(iconName);
}

IconBasedDockItem::IconBasedDockItem(DockPanel* parent, MultiDockModel* model, const QString& label,
                                     Qt::Orientation orientation, const QPixmap& icon,
                                     int minSize, int maxSize)
    : DockItem(parent, model, label, orientation, minSize, maxSize) {
  setIcon(icon);
}

void IconBasedDockItem::draw(QPainter* painter) const {
  const auto& icon = getIcon(size_);
  if (!icon.isNull()) {
    painter->drawPixmap(left_, top_, icon);
  } else {  // Fall-back "icon".
    QColor fillColor = model_->backgroundColor();
    fillColor.setAlphaF(kDefaultBackgroundAlpha);
    drawFallbackIcon(left_, top_, size_, model_->borderColor(), fillColor, painter);
  }
}

void IconBasedDockItem::setIcon(const QPixmap& icon) {
  if (!icon.isNull()) {
    source_ = icon.toImage();
    sourceSize_ = source_.size();
    scaledIcons_.clear();
    scaledIcons_.setMaxCost(kCachedSizes);
    // A full-resolution pager wallpaper can cost more than all its thumbnails.
    const qint64 side = isHorizontal() ? sourceSize_.height() : sourceSize_.width();
    const int count = maxSize_ - minSize_ + 1;
    if (side * side > qint64(maxSize_) * maxSize_ * count) {
      scaledIcons_.setMaxCost(count);
      for (int size = minSize_; size <= maxSize_; ++size) { getIcon(size); }
      source_ = QImage();
    }
  }
}

void IconBasedDockItem::setIconName(const QString& iconName,
    const QString& backupIconName) {
  QPixmap icon = loadIcon(iconName, DockPanel::kIconLoadSize);
  if (icon.isNull() && !backupIconName.isEmpty()) {
    icon = loadIcon(backupIconName, DockPanel::kIconLoadSize);
  }
  if (!icon.isNull()) {
    iconName_ = iconName;
    setIcon(icon);
  }
}

QSize IconBasedDockItem::iconSize(int size) const {
  if (sourceSize_.isEmpty()) { return QSize(size, size); }
  size = qBound(minSize_, size, maxSize_);
  const bool horizontal = orientation_ == Qt::Horizontal;
  const auto ratio = qreal(size) / (horizontal ? sourceSize_.height() : sourceSize_.width());
  const int other = qRound(ratio * (horizontal ? sourceSize_.width() : sourceSize_.height()));
  // Qt returns a null image when the short side rounds to zero.
  if (!other) { return QSize(size, size); }
  return horizontal ? QSize(other, size) : QSize(size, other);
}

const QPixmap& IconBasedDockItem::getIcon(int size) const {
  static const QPixmap empty;
  size = qBound(minSize_, size, maxSize_);
  if (auto* cached = scaledIcons_.object(size)) { return *cached; }

  if (source_.isNull()) { return empty; }
  auto scaled = orientation_ == Qt::Horizontal
      ? source_.scaledToHeight(size, Qt::SmoothTransformation)
      : source_.scaledToWidth(size, Qt::SmoothTransformation);
  auto* pixmap = new QPixmap(QPixmap::fromImage(std::move(scaled)));
  pixmap->setDevicePixelRatio(1.0);
  scaledIcons_.insert(size, pixmap);
  return *pixmap;
}

}  // namespace crystaldock
