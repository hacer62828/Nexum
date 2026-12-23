// SPDX-License-Identifier: GPL-3.0-only
#include "BedrockManagerDialog.h"

#include "Application.h"
#include "settings/SettingsObject.h"

#include <QByteArray>
#include <QCryptographicHash>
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
        if (m_profileRunner && m_profileRunner->state() != QProcess::NotRunning) {
            QMessageBox::warning(this, tr("Bedrock is already being managed"),
                                 tr("Nexum is already running a Bedrock profile session. Close that game before starting another profile."));
            return;
        }

        const QByteArray profileHash = QCryptographicHash::hash(item->text().toUtf8(), QCryptographicHash::Sha256).toHex();
        const QString profileRoot = QDir(APPLICATION->dataRoot()).filePath(QStringLiteral("bedrock-profiles/") + QString::fromLatin1(profileHash));
        if (!QDir().mkpath(profileRoot)) {
            QMessageBox::critical(this, tr("Profile storage unavailable"),
                                  tr("Nexum could not create the storage folder for this Bedrock profile."));
            return;
        }

        auto quotePowerShell = [](QString value) {
            value.replace("'", "''");
            return QStringLiteral("'") + value + QStringLiteral("'");
        };

        QString script = QString::fromUtf8(R"PS(
$ErrorActionPreference = 'Stop'
$target = [System.IO.Path]::GetFullPath(@@TARGET@@).TrimEnd([char]'\')
$profileRoot = @@PROFILE@@
$pkg = Get-AppxPackage -Name Microsoft.MinecraftUWP | Where-Object {
    [System.IO.Path]::GetFullPath($_.InstallLocation).TrimEnd([char]'\') -ieq $target
} | Select-Object -First 1
if ($null -eq $pkg) { throw 'No registered Minecraft Bedrock package matches the selected folder.' }

$manifest = Get-AppxPackageManifest -Package $pkg.PackageFullName
$app = @($manifest.Package.Applications.Application)[0]
if ($null -eq $app) { throw 'The package manifest does not contain an application entry.' }
$processName = [System.IO.Path]::GetFileNameWithoutExtension([string]$app.Executable)
if ([string]::IsNullOrWhiteSpace($processName)) { $processName = 'Minecraft.Windows' }

if (Get-Process -Name $processName -ErrorAction SilentlyContinue) {
    throw 'Minecraft Bedrock is already running. Close it before switching profiles.'
}

$packageData = Join-Path $env:LOCALAPPDATA ('Packages\' + $pkg.PackageFamilyName)
if (-not (Test-Path -LiteralPath $packageData)) {
    throw 'Windows app data for the registered Minecraft package could not be found.'
}

$folders = @('LocalState', 'RoamingState', 'LocalCache', 'Settings')
$loadedFolders = @()
$sessionRoot = Join-Path $env:TEMP ('NexumBedrock-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $sessionRoot -Force | Out-Null
New-Item -ItemType Directory -Path $profileRoot -Force | Out-Null

function Copy-Folder([string]$Source, [string]$Destination) {
    if (Test-Path -LiteralPath $Destination) {
        Remove-Item -LiteralPath $Destination -Recurse -Force
    }
    if (Test-Path -LiteralPath $Source) {
        Copy-Item -LiteralPath $Source -Destination $Destination -Recurse -Force
    }
}

try {
    # Seed a new profile from the currently installed Bedrock data, preserving existing worlds.
    if (-not (Test-Path -LiteralPath (Join-Path $profileRoot 'LocalState'))) {
        foreach ($name in $folders) {
            $source = Join-Path $packageData $name
            $destination = Join-Path $profileRoot $name
            if (Test-Path -LiteralPath $source) {
                Copy-Item -LiteralPath $source -Destination $destination -Recurse -Force
            }
        }
    }

    # Save the current Windows-managed data, then stage this Nexum profile.
    foreach ($name in $folders) {
        $packageFolder = Join-Path $packageData $name
        $backupFolder = Join-Path $sessionRoot $name
        $profileFolder = Join-Path $profileRoot $name
        if (Test-Path -LiteralPath $packageFolder) {
            Copy-Item -LiteralPath $packageFolder -Destination $backupFolder -Recurse -Force
        }
        if (Test-Path -LiteralPath $packageFolder) {
            Remove-Item -LiteralPath $packageFolder -Recurse -Force
        }
        if (Test-Path -LiteralPath $profileFolder) {
            Copy-Item -LiteralPath $profileFolder -Destination $packageFolder -Recurse -Force
        } else {
            New-Item -ItemType Directory -Path $packageFolder -Force | Out-Null
        }
        $loadedFolders += $name
    }

    Start-Process ('shell:AppsFolder\' + $pkg.PackageFamilyName + '!' + $app.Id)
    $deadline = (Get-Date).AddSeconds(45)
    $gameProcesses = @()
    do {
        Start-Sleep -Seconds 1
        $gameProcesses = @(Get-Process -Name $processName -ErrorAction SilentlyContinue)
    } while ($gameProcesses.Count -eq 0 -and (Get-Date) -lt $deadline)

    if ($gameProcesses.Count -eq 0) {
        throw 'Windows accepted the launch request, but the Bedrock process did not appear within 45 seconds.'
    }

    # Keep this helper alive until every process for this app has exited.
    do {
        Start-Sleep -Seconds 2
        $gameProcesses = @(Get-Process -Name $processName -ErrorAction SilentlyContinue)
    } while ($gameProcesses.Count -gt 0)
}
finally {
    # Save the selected profile's latest data and restore the original Windows app data.
    foreach ($name in $folders) {
        $packageFolder = Join-Path $packageData $name
        $profileFolder = Join-Path $profileRoot $name
        $backupFolder = Join-Path $sessionRoot $name

        if ($loadedFolders -contains $name) {
            if (Test-Path -LiteralPath $packageFolder) {
                Copy-Folder $packageFolder $profileFolder
                Remove-Item -LiteralPath $packageFolder -Recurse -Force
            }
        }
        if (Test-Path -LiteralPath $backupFolder) {
            Copy-Item -LiteralPath $backupFolder -Destination $packageFolder -Recurse -Force
        }
    }
    Remove-Item -LiteralPath $sessionRoot -Recurse -Force -ErrorAction SilentlyContinue
}
)PS");
        script.replace("@@TARGET@@", quotePowerShell(folder));
        script.replace("@@PROFILE@@", quotePowerShell(profileRoot));

        const QByteArray encodedScript(reinterpret_cast<const char*>(script.utf16()), script.size() * 2);
        const QString encoded = QString::fromLatin1(encodedScript.toBase64());
        auto* process = new QProcess(APPLICATION);
        m_profileRunner = process;
        process->setProcessChannelMode(QProcess::MergedChannels);
        connect(process, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this,
                [this, process, profileName = item->text()](int exitCode, QProcess::ExitStatus) {
                    const QString output = QString::fromUtf8(process->readAll());
                    m_profileRunner = nullptr;
                    process->deleteLater();
                    if (exitCode == 0) {
                        m_status->setText(tr("Bedrock profile %1 closed. Its worlds and settings were saved.").arg(profileName));
                    } else {
                        QMessageBox::critical(this, tr("Bedrock profile session failed"),
                                              tr("Nexum could not complete the Bedrock profile session. Check that Bedrock is closed, then inspect this error:\n\n%1")
                                                  .arg(output.trimmed()));
                    }
                });
        connect(process, &QProcess::errorOccurred, this, [this, process](QProcess::ProcessError error) {
            if (error == QProcess::FailedToStart) {
                m_profileRunner = nullptr;
                QMessageBox::critical(this, tr("Launch failed"),
                                      tr("Nexum could not start PowerShell to manage the Bedrock profile."));
                process->deleteLater();
            }
        });
        process->start("powershell.exe", { "-NoProfile", "-NonInteractive", "-ExecutionPolicy", "Bypass", "-EncodedCommand", encoded });
        m_status->setText(tr("Preparing isolated worlds and settings for %1…").arg(item->text()));
        return;
    }

    const QString executable = QDir(folder).filePath("Minecraft.Windows.exe");
    if (QFileInfo(executable).isFile()) {
        QMessageBox::information(this, tr("Profile isolation unavailable"),
                                 tr("This standalone executable does not expose the Windows Store app-data container. Nexum can launch it, but cannot safely isolate its worlds and settings yet."));
        if (!QProcess::startDetached(executable, {}, folder)) {
            QMessageBox::critical(this, tr("Launch failed"), tr("Windows could not start Minecraft.Windows.exe."));
        } else {
            m_status->setText(tr("Launch request sent for %1. Profile data isolation is unavailable for this executable.").arg(item->text()));
        }
        return;
    }
    QMessageBox::warning(this, tr("Unsupported installation"),
                         tr("This folder is not a registered Microsoft Store package and does not contain Minecraft.Windows.exe."));
#elif defined(Q_OS_MACOS)
    const QString appBundle = QDir(folder).filePath("Minecraft.app");
    if (QFileInfo(appBundle).isDir() && QProcess::startDetached("open", { appBundle })) {
        m_status->setText(tr("Launch request sent for %1. Profile data isolation is unavailable for this app bundle.").arg(item->text()));
        return;
    }
    QMessageBox::warning(this, tr("Unsupported installation"),
                         tr("The official Minecraft for Windows Bedrock package cannot run natively on macOS."));
#else
    const QString executable = QDir(folder).filePath("Minecraft");
    if (QFileInfo(executable).isFile() && QProcess::startDetached(executable, {}, folder)) {
        m_status->setText(tr("Launch request sent for %1. Profile data isolation is unavailable for this executable.").arg(item->text()));
        return;
    }
    QMessageBox::warning(this, tr("Unsupported installation"),
                         tr("The official Minecraft for Windows Bedrock package cannot run natively on this platform. A compatible native executable is required."));
#endif
}
