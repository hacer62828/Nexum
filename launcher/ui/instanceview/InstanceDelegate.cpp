// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (C) 2022 Sefa Eyeoglu <contact@scrumplex.net>
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *
 * This file incorporates work covered by the following copyright and
 * permission notice:
 *
 *      Copyright 2013-2021 MultiMC Contributors
 *
 *      Licensed under the Apache License, Version 2.0 (the "License");
 *      you may not use this file except in compliance with the License.
 *      You may obtain a copy of the License at
 *
 *          http://www.apache.org/licenses/LICENSE-2.0
 *
 *      Unless required by applicable law or agreed to in writing, software
 *      distributed under the License is distributed on an "AS IS" BASIS,
 *      WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *      See the License for the specific language governing permissions and
 *      limitations under the License.
 */

#include "InstanceDelegate.h"
#include <QApplication>
#include <QDebug>
#include <QPainter>
#include <QTextLayout>
#include <QTextOption>
#include <QtMath>

#include <QIcon>
#include <QTextEdit>
#include "BaseInstance.h"
#include "InstanceList.h"

void ListViewDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);

    painter->save();
    painter->setClipRect(opt.rect);
    painter->setRenderHint(QPainter::Antialiasing, true);

    const QRect card = opt.rect.adjusted(0, 0, -1, -6);
    const bool selected = (opt.state & QStyle::State_Selected);
    const QColor cardFill(9, 12, 16, selected ? 218 : 188);
    painter->setPen(QPen(selected ? QColor(50, 211, 150, 230) : QColor(255, 255, 255, 28), selected ? 2 : 1));
    painter->setBrush(cardFill);
    painter->drawRoundedRect(card, 9, 9);

    const QRect imageRect(card.left() + 12, card.top() + 12, 150, card.height() - 24);
    painter->setPen(Qt::NoPen);
    painter->setBrush(QColor(0, 0, 0, 90));
    painter->drawRoundedRect(imageRect, 5, 5);
    opt.icon.paint(painter, imageRect.adjusted(3, 3, -3, -3), Qt::AlignCenter,
                   (opt.state & QStyle::State_Enabled) ? QIcon::Normal : QIcon::Disabled,
                   (opt.state & QStyle::State_Open) ? QIcon::On : QIcon::Off);

    auto* instance = static_cast<BaseInstance*>(index.data(InstanceList::InstancePointerRole).value<void*>());
    const int textLeft = imageRect.right() + 18;
    const int rightInfoWidth = 128;
    const int textWidth = qMax(100, card.right() - textLeft - rightInfoWidth - 22);
    const QRect titleRect(textLeft, card.top() + 20, textWidth, 32);
    const QRect subtitleRect(textLeft, titleRect.bottom() + 5, textWidth, 25);

    QString title = opt.text;
    if (title.isEmpty())
        title = index.data(Qt::DisplayRole).toString();

    QFont titleFont = opt.font;
    titleFont.setBold(true);
    titleFont.setPointSize(qMax(12, titleFont.pointSize() + 2));
    painter->setFont(titleFont);
    painter->setPen(QColor(248, 249, 250));
    painter->drawText(titleRect, Qt::AlignVCenter | Qt::AlignLeft,
                      painter->fontMetrics().elidedText(title, Qt::ElideRight, titleRect.width()));

    QString details = instance ? instance->getStatusbarDescription() : QString();
    if (details.isEmpty())
        details = QObject::tr("Minecraft instance");
    QFont detailFont = opt.font;
    detailFont.setPointSize(qMax(9, detailFont.pointSize()));
    painter->setFont(detailFont);
    painter->setPen(QColor(216, 221, 226, 225));
    painter->drawText(subtitleRect, Qt::AlignVCenter | Qt::AlignLeft,
                      painter->fontMetrics().elidedText(details, Qt::ElideRight, subtitleRect.width()));

    QString stateText;
    QColor stateColor(190, 198, 205);
    if (instance && instance->isRunning()) {
        stateText = QObject::tr("RUNNING");
        stateColor = QColor(69, 211, 145);
    } else if (instance && (instance->hasCrashed() || instance->hasVersionBroken())) {
        stateText = QObject::tr("NEEDS ATTENTION");
        stateColor = QColor(255, 173, 91);
    } else {
        stateText = QObject::tr("READY");
    }
    const QRect stateRect(card.right() - rightInfoWidth - 4, card.top() + 15, rightInfoWidth, 24);
    QFont stateFont = opt.font;
    stateFont.setBold(true);
    stateFont.setPointSize(qMax(8, stateFont.pointSize() - 1));
    painter->setFont(stateFont);
    painter->setPen(stateColor);
    painter->drawText(stateRect, Qt::AlignRight | Qt::AlignVCenter, stateText);

    painter->restore();
}

QSize ListViewDelegate::sizeHint(const QStyleOptionViewItem&, const QModelIndex&) const
{
    return QSize(320, 126);
}

class NoReturnTextEdit : public QTextEdit {
    Q_OBJECT
   public:
    explicit NoReturnTextEdit(QWidget* parent) : QTextEdit(parent)
    {
        setTextInteractionFlags(Qt::TextEditorInteraction);
        setHorizontalScrollBarPolicy(Qt::ScrollBarPolicy::ScrollBarAlwaysOff);
        setVerticalScrollBarPolicy(Qt::ScrollBarPolicy::ScrollBarAlwaysOff);
    }
    bool event(QEvent* event) override
    {
        auto eventType = event->type();
        if (eventType == QEvent::KeyPress || eventType == QEvent::KeyRelease) {
            QKeyEvent* keyEvent = static_cast<QKeyEvent*>(event);
            auto key = keyEvent->key();
            if ((key == Qt::Key_Return || key == Qt::Key_Enter) && eventType == QEvent::KeyPress) {
                emit editingDone();
                return true;
            }
            if (key == Qt::Key_Tab) {
                return true;
            }
        }
        return QTextEdit::event(event);
    }
   signals:
    void editingDone();
};

void ListViewDelegate::updateEditorGeometry(QWidget* editor,
                                            const QStyleOptionViewItem& option,
                                            [[maybe_unused]] const QModelIndex& index) const
{
    editor->setGeometry(option.rect.adjusted(176, 12, -150, -12));
}

void ListViewDelegate::setEditorData(QWidget* editor, const QModelIndex& index) const
{
    auto text = index.data(Qt::EditRole).toString();
    QTextEdit* realEditor = qobject_cast<NoReturnTextEdit*>(editor);
    realEditor->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    realEditor->append(text);
    realEditor->selectAll();
    realEditor->document()->clearUndoRedoStacks();
}

void ListViewDelegate::setModelData(QWidget* editor, QAbstractItemModel* model, const QModelIndex& index) const
{
    QTextEdit* realEditor = qobject_cast<NoReturnTextEdit*>(editor);
    QString text = realEditor->toPlainText();
    const auto before = model->data(index).toString();
    if (model->setData(index, text)) {
        emit textChanged(before, model->data(index).toString());
    }
}

QWidget* ListViewDelegate::createEditor(QWidget* parent,
                                        [[maybe_unused]] const QStyleOptionViewItem& option,
                                        [[maybe_unused]] const QModelIndex& index) const
{
    auto editor = new NoReturnTextEdit(parent);
    connect(editor, &NoReturnTextEdit::editingDone, this, &ListViewDelegate::editingDone);
    return editor;
}

void ListViewDelegate::editingDone()
{
    NoReturnTextEdit* editor = qobject_cast<NoReturnTextEdit*>(sender());
    emit commitData(editor);
    emit closeEditor(editor);
}

#include "InstanceDelegate.moc"
