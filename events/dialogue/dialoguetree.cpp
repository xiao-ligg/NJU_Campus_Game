#include "dialoguetree.h"
#include "../../map/map.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDir>
#include <QCoreApplication>
#include <QVariant>
#include <QDebug>

bool DialogueTree::loadFromJson(const QString& filePath) {
    // 尝试多个可能的路径
    QStringList possiblePaths;
    possiblePaths << filePath;  // 原始路径
    possiblePaths << QDir::currentPath() + "/" + filePath;  // 当前工作目录
    possiblePaths << QCoreApplication::applicationDirPath() + "/" + filePath;  // 可执行文件目录

    QFile file;
    QString actualPath;
    bool found = false;

    for (const QString& path : possiblePaths) {
        file.setFileName(path);
        if (file.open(QIODevice::ReadOnly)) {
            actualPath = path;
            found = true;
            // qDebug() << "Found dialogue file at:" << actualPath;
            break;
        }
    }

    if (!found) {
        qWarning() << "Failed to open dialogue file. Tried paths:";
        for (const QString& path : possiblePaths) {
            qWarning() << "  -" << path;
        }
        return false;
    }

    qDebug() << "Reading dialogue file:" << actualPath;
    qint64 fileSize = file.size();
    qDebug() << "File size:" << fileSize << "bytes";

    // 检查文件大小，防止读取过大的文件
    const qint64 MAX_FILE_SIZE = 10 * 1024 * 1024; // 10MB
    if (fileSize > MAX_FILE_SIZE) {
        qWarning() << "Dialogue file too large:" << fileSize << "bytes, max:" << MAX_FILE_SIZE;
        file.close();
        return false;
    }

    QByteArray data = file.readAll();
    file.close();

    // qDebug() << "File read, data size:" << data.size() << "bytes";

    if (data.isEmpty()) {
        qWarning() << "Dialogue file is empty:" << actualPath;
        return false;
    }

    // qDebug() << "Parsing JSON...";
    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(data, &parseError);

    if (parseError.error != QJsonParseError::NoError) {
        qWarning() << "JSON parse error in dialogue file:" << actualPath;
        qWarning() << "Error:" << parseError.errorString() << "at offset" << parseError.offset;
        return false;
    }

    if (!doc.isObject()) {
        qWarning() << "Invalid JSON format in dialogue file:" << actualPath;
        return false;
    }

    // qDebug() << "JSON parsed successfully";

    QJsonObject root = doc.object();

    // 读取根节点ID
    if (root.contains("rootNodeId")) {
        m_rootNodeId = root["rootNodeId"].toInt();
    }

    // 读取所有节点
    if (!root.contains("nodes") || !root["nodes"].isArray()) {
        qWarning() << "No 'nodes' array in dialogue file:" << actualPath;
        return false;
    }

    QJsonArray nodesArray = root["nodes"].toArray();
    for (const QJsonValue& nodeValue : nodesArray) {
        if (!nodeValue.isObject()) continue;

        QJsonObject nodeObj = nodeValue.toObject();
        DialogueNode node;

        // 基本信息
        node.nodeId = nodeObj["nodeId"].toInt();

        // 安全地读取字符串，防止字符串过大导致崩溃
        QString speakerName = nodeObj["speakerName"].toString();
        if (speakerName.size() > 1000) {
            qWarning() << "Speaker name too long (" << speakerName.size() << "), truncating to 1000";
            speakerName = speakerName.left(1000);
        }
        node.speakerName = speakerName;

        QString text = nodeObj["text"].toString();
        if (text.size() > 10000) {
            qWarning() << "Text too long (" << text.size() << "), truncating to 10000";
            text = text.left(10000);
        }
        node.text = text;

        QString portraitPath = nodeObj.value("portraitPath").toString();
        if (portraitPath.size() > 500) {
            qWarning() << "Portrait path too long (" << portraitPath.size() << "), truncating to 500";
            portraitPath = portraitPath.left(500);
        }
        node.portraitPath = portraitPath;

        QString backgroundPath = nodeObj.value("backgroundPath").toString();
        if (backgroundPath.size() > 500) {
            qWarning() << "Background path too long (" << backgroundPath.size() << "), truncating to 500";
            backgroundPath = backgroundPath.left(500);
        }
        node.backgroundPath = backgroundPath;

        // 自动跳转
        node.autoNextNodeId = nodeObj.value("autoNextNodeId").toInt(-1);
        node.autoDelay = nodeObj.value("autoDelay").toDouble(0.0);

        // 读取选项
        if (nodeObj.contains("choices") && nodeObj["choices"].isArray()) {
            QJsonArray choicesArray = nodeObj["choices"].toArray();
            for (const QJsonValue& choiceValue : choicesArray) {
                if (!choiceValue.isObject()) continue;

                QJsonObject choiceObj = choiceValue.toObject();
                DialogueChoice choice;

                // 安全地读取选项文本
                QString choiceText = choiceObj["text"].toString();
                if (choiceText.size() > 500) {
                    qWarning() << "Choice text too long (" << choiceText.size() << "), truncating to 500";
                    choiceText = choiceText.left(500);
                }
                choice.text = choiceText;
                choice.nextNodeId = choiceObj["nextNodeId"].toInt(-1);

                // 读取需求条件
                if (choiceObj.contains("requirements") && choiceObj["requirements"].isObject()) {
                    QJsonObject reqObj = choiceObj["requirements"].toObject();
                    for (const QString& key : reqObj.keys()) {
                        choice.requirements[key] = reqObj[key].toInt();
                    }
                }

                // 读取属性效果
                if (choiceObj.contains("attributeEffects") && choiceObj["attributeEffects"].isObject()) {
                    QJsonObject effectsObj = choiceObj["attributeEffects"].toObject();
                    for (const QString& key : effectsObj.keys()) {
                        choice.attributeEffects[key] = effectsObj[key].toInt();
                    }
                }

                // 读取触发事件
                if (choiceObj.contains("triggerEvent")) {
                    QJsonObject triggerObj = choiceObj["triggerEvent"].toObject();
                    QString eventType = triggerObj["type"].toString();
                    if (eventType.size() > 100) {
                        qWarning() << "Event type too long (" << eventType.size() << "), truncating to 100";
                        eventType = eventType.left(100);
                    }
                    choice.triggerEventType = eventType;

                    // 读取事件属性
                    if (triggerObj.contains("props") && triggerObj["props"].isObject()) {
                        QJsonObject propsObj = triggerObj["props"].toObject();
                        for (const QString& key : propsObj.keys()) {
                            // 检查key长度
                            QString safeKey = key;
                            if (safeKey.size() > 100) {
                                qWarning() << "Property key too long (" << safeKey.size() << "), truncating to 100";
                                safeKey = safeKey.left(100);
                            }

                            QJsonValue propValue = propsObj[key];
                            if (propValue.isDouble()) {
                                choice.triggerEventProps[safeKey] = propValue.toDouble();
                            } else if (propValue.isBool()) {
                                choice.triggerEventProps[safeKey] = propValue.toBool();
                            } else {
                                QString propStr = propValue.toString();
                                // 限制字符串属性的大小
                                if (propStr.size() > 1000) {
                                    qWarning() << "Property value too long (" << propStr.size() << "), truncating to 1000";
                                    propStr = propStr.left(1000);
                                }
                                choice.triggerEventProps[safeKey] = propStr;
                            }
                        }
                    }
                }

                node.choices.append(choice);
            }
        }

        m_nodes[node.nodeId] = node;
    }

    // qDebug() << "Loaded dialogue tree from" << actualPath
    //          << "with" << m_nodes.size() << "nodes";

    return !m_nodes.isEmpty();
}

bool DialogueTree::loadFromMapEvent(const MapEvent* mapEvent) {
    if (!mapEvent) return false;

    clear();

    // 从 MapEvent props 读取简单对话信息
    QString text = "Hello!";
    QString speaker = "";

    auto textIt = mapEvent->props.find("dialogueText");
    if (textIt != mapEvent->props.end()) {
        text = textIt->second.toString();
    }

    auto speakerIt = mapEvent->props.find("speakerName");
    if (speakerIt != mapEvent->props.end()) {
        speaker = speakerIt->second.toString();
    }

    createSimpleDialogue(text, speaker);
    return true;
}

void DialogueTree::createSimpleDialogue(const QString& text, const QString& speakerName) {
    clear();

    DialogueNode node;
    node.nodeId = 0;
    node.speakerName = speakerName;
    node.text = text;
    node.autoNextNodeId = -1;  // 结束节点

    // 添加一个"确定"选项
    DialogueChoice choice;
    choice.text = "确定";
    choice.nextNodeId = -1;
    node.choices.append(choice);

    m_nodes[0] = node;
    m_rootNodeId = 0;
}

const DialogueNode* DialogueTree::getNode(int nodeId) const {
    auto it = m_nodes.find(nodeId);
    if (it != m_nodes.end()) {
        return &it.value();
    }
    return nullptr;
}

const DialogueNode* DialogueTree::getRootNode() const {
    return getNode(m_rootNodeId);
}

void DialogueTree::addNode(const DialogueNode& node) {
    m_nodes[node.nodeId] = node;
}

void DialogueTree::clear() {
    m_nodes.clear();
    m_rootNodeId = 0;
}

