// Copyright (C) 2026 by Christian R Halaszovich
// SPDX-License-Identifier: GPL-3.0

#include "SoundLocalizationTeaching.h"
#include <QMediaDevices>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDebug>
#include <QLabel>
#include <QPushButton>
#include <QResource>
#include <QFile>
#include <cmath>
#include <cstring>

constexpr int SAMPLE_RATE = 48000;
constexpr int MAX_ITD = 800; // Maximum ITD in microseconds

SoundLocalizationTeaching::SoundLocalizationTeaching(QWidget *parent)
    : QMainWindow(parent)
{
	m_currentDevice = QMediaDevices::defaultAudioOutput();
	m_audioFormat.setChannelCount(2);
	m_audioFormat.setSampleRate(SAMPLE_RATE);
	m_audioFormat.setSampleFormat(QAudioFormat::Float);
	if (!m_currentDevice.isFormatSupported(m_audioFormat))
	{
		qWarning() << "Default audio output device does not support the desired audio format.";
	}
	m_audioSink = std::make_unique<QAudioSink>(m_currentDevice, m_audioFormat);
	m_audioSink->setVolume(0.25f);
	
	QWidget* window = new QWidget;
	QVBoxLayout* layout = new QVBoxLayout;
	auto* lbl = new QLabel("<h3>Sound Localization Teaching</h3><p>Current audio output device:</p><p>" + m_currentDevice.description() + "</p>");
	layout->addWidget(lbl);
	auto* lblITD = new QLabel("ITD (µs): 0");
	layout->addWidget(lblITD);
	m_itdSlider = new QSlider(Qt::Horizontal);
	m_itdSlider->setRange(-MAX_ITD, MAX_ITD);
	QObject::connect(m_itdSlider, &QSlider::valueChanged, [this, lblITD](int value) {
		lblITD->setText(QString("ITD (µs): %1").arg(value));
		});
	layout->addWidget(m_itdSlider);
	auto* btnResetITD = new QPushButton("Reset ITD");
	QObject::connect(btnResetITD, &QPushButton::clicked, [this, lblITD]() {
		m_itdSlider->setValue(0);
		lblITD->setText("ITD (µs): 0");
		});
	layout->addWidget(btnResetITD);
	m_playITD = new QPushButton("Play ITD");
	QObject::connect(m_playITD, &QPushButton::clicked, this, &SoundLocalizationTeaching::playITD);
	layout->addWidget(m_playITD);
	layout->addSpacing(20);
	auto* layout_sliders = new QHBoxLayout;
	auto* layout_left = new QVBoxLayout;
	auto* lblLeft = new QLabel("Left (dB):\n0");
	layout_left->addWidget(lblLeft);
	m_leftSlider = new QSlider(Qt::Vertical);
	m_leftSlider->setRange(-20, 0);
	QObject::connect(m_leftSlider, &QSlider::valueChanged, [this, lblLeft](int value) {
		lblLeft->setText(QString("Left (dB):\n%1").arg(value));
		});
	layout_left->addWidget(m_leftSlider);
	auto* layout_right = new QVBoxLayout;
	auto* lblRight = new QLabel("Right (dB):\n0");
	layout_right->addWidget(lblRight);
	m_rightSlider = new QSlider(Qt::Vertical);
	m_rightSlider->setRange(-20, 0);
	QObject::connect(m_rightSlider, &QSlider::valueChanged, [this, lblRight](int value) {
		lblRight->setText(QString("Right (dB):\n%1").arg(value));
		});
	layout_right->addWidget(m_rightSlider);
	layout_sliders->addLayout(layout_left);
	layout_sliders->addLayout(layout_right);
	layout->addLayout(layout_sliders);

	m_playILD = new QPushButton("Play ILD");
	QObject::connect(m_playILD, &QPushButton::clicked, this, &SoundLocalizationTeaching::playILD);
	layout->addWidget(m_playILD);
	m_playCombined = new QPushButton("Play Combined");
	QObject::connect(m_playCombined, &QPushButton::clicked, this, &SoundLocalizationTeaching::playCombined);
	layout->addWidget(m_playCombined);

	window->setLayout(layout);
	setCentralWidget(window);
	window->show();

	QFile file(":/handclap.raw");
	if (!file.open(QIODevice::ReadOnly)) {
		qDebug() << "Failed to open audio file.";
	}
	m_audioDataRaw = file.readAll();
	m_audioData.resize(m_audioDataRaw.size() / sizeof(float));
	std::memcpy(m_audioData.data(), m_audioDataRaw.constData(), m_audioData.size()*sizeof(float));

}

SoundLocalizationTeaching::~SoundLocalizationTeaching()
{}

void SoundLocalizationTeaching::playITD()
{
	// Implement the logic to play sound with ITD based on m_itdSlider value
}

void SoundLocalizationTeaching::playILD()
{
	// Implement the logic to play sound with ILD based on m_leftSlider and m_rightSlider values
	int leftVolumeDb = m_leftSlider->value();
	int rightVolumeDb = m_rightSlider->value();
	const auto Nsamples = m_audioData.size();
	std::vector<float> audioData(Nsamples * 2);
	const float factorLeft = std::pow(10.0f, leftVolumeDb / 20.0f);
	const float factorRight = std::pow(10.0f, rightVolumeDb / 20.0f);
	for (int i = 0; i < Nsamples; ++i) {
		audioData[2 * i] = std::clamp(m_audioData[i] * factorLeft, -1.0f, 1.0f);
		audioData[2 * i + 1] = std::clamp(m_audioData[i] * factorRight, -1.0f, 1.0f);
	}
	m_audioSink->reset();
	m_audioSink->start()->write(reinterpret_cast<const char*>(audioData.data()), audioData.size() * sizeof(float));
	m_audioSink->stop();
}

void SoundLocalizationTeaching::playCombined()
{
	// Implement the logic to play sound with both ITD and ILD based on slider values
	// this is a preliminary implementation
}