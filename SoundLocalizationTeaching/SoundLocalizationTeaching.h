// Copyright (C) 2026 by Christian R Halaszovich
// SPDX-License-Identifier: GPL-3.0

#pragma once

#include <QMainWindow>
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
#include "vectorscope.h"

class SoundLocalizationTeaching : public QMainWindow
{
    Q_OBJECT

public:
    SoundLocalizationTeaching(QWidget *parent = nullptr);
    ~SoundLocalizationTeaching();

signals:
    void dataReady(const std::vector<float>& stereoAudio);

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
	VectorScope* m_vectorScope{};
	std::vector<float> m_audioData{};
	std::unique_ptr<QAudioSink> m_audioSink{};

	void playAudio(const std::vector<float>& audioData);

protected:
	void closeEvent(QCloseEvent *event) override;

private slots:
	void loadDefaultAudioData();
	void playITD();
	void playILD();
	void playCombined();
	void deviceChanged(int index);
	void updateAudioDevices();
	void loadAudioData();
	void showAboutDialog();
};

