// Copyright (C) 2026 by Christian R Halaszovich
// SPDX-License-Identifier: GPL-3.0

#pragma once

#include <QtWidgets/QMainWindow>
#include <QAudioDevice>
#include <QAudioSink>
#include <QAudioFormat>
#include <QMediaDevices>
#include <QPushButton>
#include <QComboBox>
#include <QSlider>
#include <QByteArray>
#include <vector>
#include <memory>

class SoundLocalizationTeaching : public QMainWindow
{
    Q_OBJECT

public:
    SoundLocalizationTeaching(QWidget *parent = nullptr);
    ~SoundLocalizationTeaching();

private:
    QAudioDevice m_currentDevice;
	QAudioFormat m_audioFormat{};
	QMediaDevices* m_devices{};
	QComboBox* m_deviceBox{};
    QPushButton* m_playITD{};
	QPushButton* m_playILD{};
	QPushButton* m_playCombined{};
	QSlider* m_itdSlider{};
	QSlider* m_leftSlider{};
	QSlider* m_rightSlider{};
	QByteArray m_audioDataRaw{};
	std::vector<float> m_audioData{};
	std::unique_ptr<QAudioSink> m_audioSink{};

private slots:
	void playITD();
	void playILD();
	void playCombined();
	void deviceChanged(int index);
	void updateAudioDevices();
};

