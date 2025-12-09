#pragma once
#include <QWidget>
#include <QLabel>
#include <QSpinBox>
#include <QPushButton>

/**
 * @brief 幸运游戏UI组件
 */
class LuckyWidget : public QWidget {
    Q_OBJECT
public:
    explicit LuckyWidget(QWidget* parent = nullptr);
    
    /**
     * @brief 设置赌注范围
     */
    void setBetRange(int min, int max);
    
    /**
     * @brief 显示游戏结果
     * @param won 是否获胜
     * @param payout 奖金
     */
    void showResult(bool won, int payout);
    
    /**
     * @brief 重置游戏界面
     */
    void reset();
    
signals:
    void betPlaced(int amount);
    void playRequested();
    
private slots:
    void onPlayButtonClicked();
    
private:
    void setupUI();
    
    QWidget* m_panel = nullptr;
    QLabel* m_titleLabel = nullptr;
    QLabel* m_instructionLabel = nullptr;
    QSpinBox* m_betSpinBox = nullptr;
    QPushButton* m_playButton = nullptr;
    QLabel* m_resultLabel = nullptr;
};

