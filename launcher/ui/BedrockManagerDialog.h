// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QDialog>

class QLineEdit;
class QLabel;
class QListWidget;
class QProcess;

class BedrockManagerDialog final : public QDialog {
    Q_OBJECT

public:
    explicit BedrockManagerDialog(QWidget* parent = nullptr);

private:
    void loadProfiles();
    void saveProfiles();
    void selectCurrentProfile();
    void saveCurrentProfile();
    void browseForFolder();
    void addInstance();
    void removeInstance();
    void launchSelected();
    static bool isBedrockFolder(const QString& path);

    QLineEdit* m_pathEdit = nullptr;
    QListWidget* m_instances = nullptr;
    QLabel* m_status = nullptr;
    QProcess* m_profileRunner = nullptr;
};
