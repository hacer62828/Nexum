// SPDX-License-Identifier: GPL-3.0-only
#include "BedrockManagerDialog.h"

#include "Application.h"
#include "settings/SettingsObject.h"

#include <QByteArray>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QVBoxLayout>
#include <QVariantMap>

BedrockManagerDialog::BedrockManagerDialog(QWidget* parent) : QDialog(parent)
{
    setWindowTitle(tr("Nexum-Bedrock"));
    setMinimumSize(620, 430);

    auto* layout = new QVBoxLayout(this);
    auto* heading = new QLabel(tr("<h2>Nexum-Bedrock</h2><p>Manage and launch existing Minecraft Bedrock installations.</p>"), this);
    heading->setWordWrap(true);
    layout->addWidget(heading);

    layout->addWidget(new QLabel(tr("Bedrock installation folder"), this));
    auto* pathRow = new QHBoxLayout();
    m_pathEdit = new QLineEdit(this);
    m_pathEdit->setPlaceholderText(tr("Select the folder containing Minecraft.Windows.exe or AppxManifest.xml"));
    auto* browseButton = new QPushButton(tr("Browse…"), this);
    auto* saveButton = new QPushButton(tr("Save folder"), this);
    pathRow->addWidget(m_pathEdit, 1);
    pathRow->addWidget(browseButton);
    pathRow->addWidget(saveButton);
    layout->addLayout(pathRow);

    layout->addWidget(new QLabel(tr("Bedrock instances"), this));
    m_instances = new QListWidget(this);
    m_instances->setSelectionMode(QAbstractItemView::SingleSelection);
    layout->addWidget(m_instances, 1);

    auto* instanceButtons = new QHBoxLayout();
    auto* addButton = new QPushButton(tr("Add instance"), this);
    auto* removeButton = new QPushButton(tr("Remove instance"), this);
    auto* launchButton = new QPushButton(tr("Launch Bedrock"), this);
    launchButton->setDefault(true);
    instanceButtons->addWidget(addButton);
    instanceButtons->addWidget(removeButton);
    instanceButtons->addStretch(1);
    instanceButtons->addWidget(launchButton);
    layout->addLayout(instanceButtons);

    m_status = new QLabel(tr("Each instance points to its own selected installation folder."), this);
    m_status->setWordWrap(true);
    layout->addWidget(m_status);

    connect(browseButton, &QPushButton::clicked, this, &BedrockManagerDialog::browseForFolder);
    connect(saveButton, &QPushButton::clicked, this, &BedrockManagerDialog::saveCurrentProfile);
    connect(addButton, &QPushButton::clicked, this, &BedrockManagerDialog::addInstance);
    connect(removeButton, &QPushButton::clicked, this, &BedrockManagerDialog::removeInstance);
    connect(launchButton, &QPushButton::clicked, this, &BedrockManagerDialog::launchSelected);
    connect(m_instances, &QListWidget::currentItemChanged, this, [this] { selectCurrentProfile(); });
    connect(m_instances, &QListWidget::itemDoubleClicked, this, [this] { launchSelected(); });

    loadProfiles();
}

void BedrockManagerDialog::loadProfiles()
{
    auto settings = APPLICATION->settings();
    settings->getOrRegisterSetting("BedrockInstances", QVariantMap());
    settings->getOrRegisterSetting("BedrockInstallPath", QString());
    const QVariantMap profiles = settings->get("BedrockInstances").toMap();
    for (auto it = profiles.cbegin(); it != profiles.cend(); ++it) {
        auto* item = new QListWidgetItem(it.key(), m_instances);
        item->setData(Qt::UserRole, it.value().toString());
    }

    if (m_instances->count() == 0) {
        const QString savedPath = settings->get("BedrockInstallPath").toString();
        if (!savedPath.isEmpty()) {
            auto* item = new QListWidgetItem(tr("Default"), m_instances);
            item->setData(Qt::UserRole, savedPath);
        }
    }

    if (m_instances->count() > 0) {
        m_instances->setCurrentRow(0);
    }
}

void BedrockManagerDialog::saveProfiles()
{
    QVariantMap profiles;
    for (int i = 0; i < m_instances->count(); ++i) {
        auto* item = m_instances->item(i);
        profiles.insert(item->text(), item->data(Qt::UserRole).toString());
    }
    APPLICATION->settings()->set("BedrockInstances", profiles);
    APPLICATION->settings()->set("BedrockInstallPath", m_pathEdit->text().trimmed());
}

void BedrockManagerDialog::selectCurrentProfile()
{
    auto* item = m_instances->currentItem();
    if (item) {
        m_pathEdit->setText(item->data(Qt::UserRole).toString());
    }
}

void BedrockManagerDialog::saveCurrentProfile()
{
    auto* item = m_instances->currentItem();
    if (!item) {
        QMessageBox::information(this, tr("No instance selected"), tr("Add or select a Bedrock instance first."));
        return;
    }

    const QString path = QDir(m_pathEdit->text().trimmed()).absolutePath();
    if (!isBedrockFolder(path)) {
        QMessageBox::warning(this, tr("Invalid Bedrock folder"),
                             tr("The selected folder does not look like a Minecraft Bedrock installation. Select a folder containing Minecraft.Windows.exe or AppxManifest.xml."));
        return;
    }

    item->setData(Qt::UserRole, path);
    saveProfiles();
    m_status->setText(tr("Saved the installation folder for %1.").arg(item->text()));
}

void BedrockManagerDialog::browseForFolder()
{
    const QString path = QFileDialog::getExistingDirectory(this, tr("Select Minecraft Bedrock folder"), m_pathEdit->text());
    if (!path.isEmpty()) {
        m_pathEdit->setText(QDir(path).absolutePath());
    }
}

void BedrockManagerDialog::addInstance()
{
    bool accepted = false;
    QString name = QInputDialog::getText(this, tr("New Bedrock instance"), tr("Instance name:"), QLineEdit::Normal,
                                         tr("Bedrock instance"), &accepted).trimmed();
    if (!accepted || name.isEmpty()) {
        return;
    }
    for (int i = 0; i < m_instances->count(); ++i) {
        if (m_instances->item(i)->text().compare(name, Qt::CaseInsensitive) == 0) {
            QMessageBox::warning(this, tr("Instance already exists"), tr("Choose a different instance name."));
            return;
        }
    }

    QString path = m_pathEdit->text().trimmed();
    if (!isBedrockFolder(path)) {
        path = QFileDialog::getExistingDirectory(this, tr("Select folder for %1").arg(name));
    }
    if (path.isEmpty()) {
        return;
    }
    path = QDir(path).absolutePath();
    if (!isBedrockFolder(path)) {
        QMessageBox::warning(this, tr("Invalid Bedrock folder"), tr("That folder does not contain a recognizable Bedrock installation."));
        return;
    }

    auto* item = new QListWidgetItem(name, m_instances);
    item->setData(Qt::UserRole, path);
    m_instances->setCurrentItem(item);
    saveProfiles();
    m_status->setText(tr("Added %1.").arg(name));
}

void BedrockManagerDialog::removeInstance()
{
    auto* item = m_instances->currentItem();
    if (!item) {
        return;
    }
    delete m_instances->takeItem(m_instances->row(item));
    saveProfiles();
    selectCurrentProfile();
}

bool BedrockManagerDialog::isBedrockFolder(const QString& path)
{
    const QDir dir(path);
    if (!dir.exists()) {
        return false;
    }
    return QFileInfo::exists(dir.filePath("Minecraft.Windows.exe")) ||
           QFileInfo::exists(dir.filePath("AppxManifest.xml")) ||
           QFileInfo(dir.filePath("Minecraft.app")).isDir() ||
           QFileInfo(dir.filePath("Minecraft")).isFile() ||
           QFileInfo(dir.filePath("Minecraft.exe")).isFile();
}

void BedrockManagerDialog::launchSelected()
{
    auto* item = m_instances->currentItem();
    if (!item) {
        QMessageBox::information(this, tr("No instance selected"), tr("Select a Bedrock instance to launch."));
        return;
    }

    const QString folder = QDir(item->data(Qt::UserRole).toString()).absolutePath();
    if (!isBedrockFolder(folder)) {
        QMessageBox::warning(this, tr("Installation not found"), tr("The selected Bedrock folder is no longer available. Update its path and try again."));
        return;
    }

#ifdef Q_OS_WIN
    const QString manifestPath = QDir(folder).filePath("AppxManifest.xml");
    if (QFileInfo::exists(manifestPath)) {
        QString escapedPath = folder;
        escapedPath.replace("'", "''");
        const QString script =
            "$target = [System.IO.Path]::GetFullPath('" + escapedPath + "').TrimEnd([char]'\\');"
            "$pkg = Get-AppxPackage -Name Microsoft.MinecraftUWP | Where-Object { "
            "[System.IO.Path]::GetFullPath($_.InstallLocation).TrimEnd([char]'\\') -ieq $target } | Select-Object -First 1;"
            "if ($null -eq $pkg) { throw 'No registered Minecraft Bedrock package matches the selected folder.' };"
            "$manifest = Get-AppxPackageManifest -Package $pkg.PackageFullName;"
            "$app = @($manifest.Package.Applications.Application)[0];"
            "if ($null -eq $app) { throw 'The package manifest does not contain an application entry.' };"
            "Start-Process ('shell:AppsFolder\\' + $pkg.PackageFamilyName + '!' + $app.Id)";
        const QByteArray encodedScript(reinterpret_cast<const char*>(script.utf16()), script.size() * 2);
        const QString encoded = QString::fromLatin1(encodedScript.toBase64());
        const bool started = QProcess::startDetached("powershell.exe",
                                                     { "-NoProfile", "-NonInteractive", "-WindowStyle", "Hidden", "-EncodedCommand", encoded });
        if (!started) {
            QMessageBox::critical(this, tr("Launch failed"), tr("Nexum could not start the Windows package activation process."));
        } else {
            m_status->setText(tr("Launch request sent to the registered Bedrock package."));
        }
        return;
    }

    const QString executable = QDir(folder).filePath("Minecraft.Windows.exe");
    if (QFileInfo(executable).isFile()) {
        if (!QProcess::startDetached(executable, {}, folder)) {
            QMessageBox::critical(this, tr("Launch failed"), tr("Windows could not start Minecraft.Windows.exe."));
        } else {
            m_status->setText(tr("Launch request sent for %1.").arg(item->text()));
        }
        return;
    }
    QMessageBox::warning(this, tr("Unsupported installation"),
                         tr("This folder is not a registered Microsoft Store package and does not contain Minecraft.Windows.exe."));
#elif defined(Q_OS_MACOS)
    const QString appBundle = QDir(folder).filePath("Minecraft.app");
    if (QFileInfo(appBundle).isDir() && QProcess::startDetached("open", { appBundle })) {
        m_status->setText(tr("Launch request sent for %1.").arg(item->text()));
        return;
    }
    QMessageBox::warning(this, tr("Unsupported installation"),
                         tr("The official Minecraft for Windows Bedrock package cannot run natively on macOS."));
#else
    const QString executable = QDir(folder).filePath("Minecraft");
    if (QFileInfo(executable).isFile() && QProcess::startDetached(executable, {}, folder)) {
        m_status->setText(tr("Launch request sent for %1.").arg(item->text()));
        return;
    }
    QMessageBox::warning(this, tr("Unsupported installation"),
                         tr("The official Minecraft for Windows Bedrock package cannot run natively on this platform. A compatible native executable is required."));
#endif
}
