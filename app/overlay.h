// SPDX-FileCopyrightText: 2026 PlankNotify contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QObject>
#include <QQmlEngine>
#include <QQuickWindow>

// Puts a window in a corner of the screen, above everything, full-screen video included, without
// taking the keyboard or the remote: a layer like Plasma's own panels and notifications use.
class Overlay : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit Overlay(QObject *parent = nullptr);

    // Sizes the window, in pixels, and puts it in the corner: 0 top left, 1 top right, 2 bottom left,
    // 3 bottom right. Called before it shows, and again when its size changes.
    Q_INVOKABLE void place(QQuickWindow *window, int corner, int width, int height);
};
