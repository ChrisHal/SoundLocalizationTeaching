// Copyright (C) 2026 by Christian R Halaszovich
// SPDX-License-Identifier: GPL-3.0

#include "SoundLocalizationTeaching.h"
#include <QGuiApplication>
#include <QCloseEvent>
#include <QMediaDevices>
#include <QAudioDecoder>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDebug>
#include <QLabel>
#include <QMenuBar>
#include <QOverload>
#include <QPushButton>
#include <QResource>
#include <QThread>
#include <QFile>
#include <QMessageBox>
#include <QFileDialog>
#include <span>
#include <numbers>
#include <cmath>
#include <cstring>
#include <fftw3.h>
#include "vectorscope.h"

constexpr int SAMPLE_RATE = 48000;
constexpr int MAX_ITD = 800; // Maximum ITD in microseconds
constexpr double MAX_RECOMMENDED_LENGTH = 2.5;

static void TimeShiftAudio(std::span<float> data, double itd)
{
	const auto N = data.size();
	double* in = fftw_alloc_real(N);
	fftw_complex* out = fftw_alloc_complex(N / 2 + 1);
	for (std::size_t i = 0; i < N; ++i)
	{
		in[i] = data[i];
	}

	fftw_plan p = fftw_plan_dft_r2c_1d(N, in, out, FFTW_ESTIMATE);
	fftw_execute(p);
	fftw_destroy_plan(p);
	for (std::size_t i = 0; i < N / 2 + 1; ++i)
	{
		double freq = static_cast<double>(i) * SAMPLE_RATE / N;
		double phaseShift = 2.0 * std::numbers::pi * freq * itd;
		double real = out[i][0];
		double imag = out[i][1];
		out[i][0] = real * cos(phaseShift) - imag * sin(phaseShift);
		out[i][1] = real * sin(phaseShift) + imag * cos(phaseShift);
	}
	fftw_plan p_inv = fftw_plan_dft_c2r_1d(N, out, in, FFTW_ESTIMATE);
	fftw_execute(p_inv);
	fftw_destroy_plan(p_inv);
	for (std::size_t i = 0; i < N; ++i)
	{
		data[i] = in[i]/N;
	}
	fftw_free(in);
	fftw_free(out);
}


SoundLocalizationTeaching::SoundLocalizationTeaching(QWidget *parent)
    : m_devices(new QMediaDevices(this)), QMainWindow(parent)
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
    //m_audioSink->setVolume(0.25f);
		
	auto* fileMenu = menuBar()->addMenu("&File");
    fileMenu->addAction("&Load Audio Data", QKeySequence("Ctrl+O"), this, &SoundLocalizationTeaching::loadAudioData);
    fileMenu->addAction("Load &Default Audio Data", QKeySequence("Ctrl+D"), this, &SoundLocalizationTeaching::loadDefaultAudioData);
    fileMenu->addAction("&Exit", QKeySequence("Ctrl+Q"), this, &SoundLocalizationTeaching::close);
    auto* windowsmenu = menuBar()->addMenu("&Tools");
	windowsmenu->addAction("&Vector Scope", this, [this]()
						   {
		if(m_vectorScope){
			if (m_vectorScope->isMinimized()) {
				m_vectorScope->showNormal();
			}
			else {
				m_vectorScope->show();
			}
			m_vectorScope->raise();
		} else {
			m_vectorScope = new VectorScope;
			m_vectorScope->setAttribute(Qt::WA_DeleteOnClose);
			QObject::connect(this, &SoundLocalizationTeaching::dataReady, m_vectorScope, &VectorScope::receiveData);
			connect(m_vectorScope, &VectorScope::destroyed, this, [this]() {
				m_vectorScope = nullptr;
			});
			m_vectorScope->show();
		}
	});
	auto* helpMenu = menuBar()->addMenu("&Help");
    helpMenu->addAction("&About", QKeySequence("Ctrl+A"), this, &SoundLocalizationTeaching::showAboutDialog);

	QWidget* window = new QWidget;
	QVBoxLayout* layout = new QVBoxLayout;
	auto* lbl = new QLabel("<h3>Sound Localization Teaching</h3><p>Please use headphones.</p><p>Current audio output device:</p>");
	layout->addWidget(lbl);

	m_deviceBox = new QComboBox;
	for (auto& deviceInfo : QMediaDevices::audioOutputs())
		m_deviceBox->addItem(deviceInfo.description(), QVariant::fromValue(deviceInfo));
	auto defaultDeviceIndex = m_deviceBox->findData(QVariant::fromValue(m_currentDevice));
	m_deviceBox->setCurrentIndex(defaultDeviceIndex);
	QObject::connect(m_deviceBox, &QComboBox::currentIndexChanged, this, &SoundLocalizationTeaching::deviceChanged);
	QObject::connect(m_devices, &QMediaDevices::audioOutputsChanged, this, &SoundLocalizationTeaching::updateAudioDevices);
	layout->addWidget(m_deviceBox);

	auto* lblITD = new QLabel("ITD (µs): 0");
    auto* layout_itd = new QHBoxLayout;
    layout_itd->addWidget(lblITD);
    auto* btnResetITD = new QPushButton("Reset ITD");
    QObject::connect(btnResetITD, &QPushButton::clicked, this, [this, lblITD]() {
        m_itdSlider->setValue(0);
        lblITD->setText("ITD (µs): 0");
    });
    layout_itd->addWidget(btnResetITD);
    layout->addLayout(layout_itd);
	m_itdSlider = new QSlider(Qt::Horizontal);
	m_itdSlider->setRange(-MAX_ITD, MAX_ITD);
    QObject::connect(m_itdSlider, &QSlider::valueChanged, this, [this, lblITD](int value) {
		lblITD->setText(QString("ITD (µs): %1").arg(value));
		});
	layout->addWidget(m_itdSlider);

	m_playITD = new QPushButton("Play ITD [a]");
	m_playITD->setShortcut(QKeySequence("a"));
	QObject::connect(m_playITD, &QPushButton::clicked, this, &SoundLocalizationTeaching::playITD);
	layout->addWidget(m_playITD);
	layout->addSpacing(20);
	auto* layout_sliders = new QHBoxLayout;
	auto* layout_left = new QVBoxLayout;
	auto* lblLeft = new QLabel("Left (dB):\n0");
	layout_left->addWidget(lblLeft);
	m_leftSlider = new QSlider(Qt::Vertical);
	m_leftSlider->setRange(-20, 3);
    QObject::connect(m_leftSlider, &QSlider::valueChanged, this, [this, lblLeft](int value) {
		lblLeft->setText(QString("Left (dB):\n%1").arg(value));
		});
	layout_left->addWidget(m_leftSlider);
	auto* layout_right = new QVBoxLayout;
	auto* lblRight = new QLabel("Right (dB):\n0");
	layout_right->addWidget(lblRight);
	m_rightSlider = new QSlider(Qt::Vertical);
	m_rightSlider->setRange(-20, 3);
    QObject::connect(m_rightSlider, &QSlider::valueChanged, this, [this, lblRight](int value) {
		lblRight->setText(QString("Right (dB):\n%1").arg(value));
		});
	layout_right->addWidget(m_rightSlider);
	layout_sliders->addLayout(layout_left);
	layout_sliders->addLayout(layout_right);
	auto* btnResetSliders = new QPushButton("Reset ILD");
    QObject::connect(btnResetSliders, &QPushButton::clicked, this, [this, lblLeft, lblRight]() {
		m_leftSlider->setValue(0);
		m_rightSlider->setValue(0);
		lblLeft->setText("Left (dB):\n0");
		lblRight->setText("Right (dB):\n0");
	});
	layout_sliders->addWidget(btnResetSliders);
	layout->addLayout(layout_sliders);

	m_playILD = new QPushButton("Play ILD [s]");
	m_playILD->setShortcut(QKeySequence("s"));
	QObject::connect(m_playILD, &QPushButton::clicked, this, &SoundLocalizationTeaching::playILD);
	layout->addWidget(m_playILD);
	m_playCombined = new QPushButton("Play Combined [d]");
	m_playCombined->setShortcut(QKeySequence("d"));
	QObject::connect(m_playCombined, &QPushButton::clicked, this, &SoundLocalizationTeaching::playCombined);
	layout->addWidget(m_playCombined);
    auto sliderVol = new QSlider(Qt::Horizontal);
    sliderVol->setRange(0, 100);
    sliderVol->setValue(100);
    connect(sliderVol, &QSlider::valueChanged, this, [this](int vol){
        qreal linearVolume = QtAudio::convertVolume(vol / qreal(100.0),
                                                    QtAudio::LogarithmicVolumeScale,
                                                    QtAudio::LinearVolumeScale);
        this->m_audioSink->setVolume(linearVolume);
    });
    auto lblVol = new QLabel("playback volume:");
    lblVol->setAlignment(Qt::AlignHCenter);
    layout->addWidget(lblVol);
    layout->addWidget(sliderVol);
	window->setLayout(layout);
	setCentralWidget(window);
	window->show();

	loadDefaultAudioData();

}

SoundLocalizationTeaching::~SoundLocalizationTeaching()
{}

void SoundLocalizationTeaching::loadDefaultAudioData()
{
	QFile file(":/handclap.raw");
	if (!file.open(QIODevice::ReadOnly)) {
		qDebug() << "Failed to open audio file.";
	}
	QByteArray audioDataRaw = file.readAll();
	m_audioData.resize(audioDataRaw.size() / sizeof(float));
	std::memcpy(m_audioData.data(), audioDataRaw.constData(), m_audioData.size() * sizeof(float));
	}

void SoundLocalizationTeaching::playAudio(const std::vector<float>& audioData)
{
	m_audioSink->reset();
	auto bytes_remaining = audioData.size() * sizeof(float);
	const char* data_ptr = reinterpret_cast<const char*>(audioData.data());
	m_audioSink->setBufferSize(bytes_remaining);
	auto* output = m_audioSink->start();
	qDebug() << "Buffer set to " << m_audioSink->bufferSize() << " bytes";
	auto waitTimeMS = m_audioSink->bufferSize() * 1000 / (SAMPLE_RATE * sizeof(float) * 2);
	while (bytes_remaining > 0) {
		auto bytes_written = output->write(data_ptr, bytes_remaining);
		if (bytes_written > 0)
		{
			data_ptr += bytes_written;
			bytes_remaining -= bytes_written;
		} else {
			qDebug() << "Error writing audio data to output.";
			QThread::sleep(std::chrono::milliseconds(waitTimeMS/2));
		}
	}
	QtAudio::Error error = m_audioSink->error();
	if (error != QtAudio::Error::NoError) {
		QMessageBox::critical(this, "Audio Error", QString("Audio Error %1 occured").arg(error));
	}
	m_audioSink->stop();
    emit dataReady(audioData);
}

void SoundLocalizationTeaching::closeEvent(QCloseEvent *event)
{
	QCoreApplication::quit();
    event->accept();
}

void SoundLocalizationTeaching::playITD()
{
	double itd = static_cast<double>(m_itdSlider->value()) / 1e6; // Convert microseconds to seconds
	std::vector<float> shiftedAudioData = m_audioData; // Copy original audio data
	TimeShiftAudio(shiftedAudioData, itd);
	const auto Nsamples = m_audioData.size();
	std::vector<float> audioData(Nsamples * 2);
	for (int i = 0; i < Nsamples; ++i) {
		audioData[2 * i] = std::clamp(m_audioData[i]*0.7f, -1.0f, 1.0f);
		audioData[2 * i + 1] = std::clamp(shiftedAudioData[i]*0.7f, -1.0f, 1.0f);
	}
	playAudio(audioData);
}

void SoundLocalizationTeaching::playILD()
{
	// Implement the logic to play sound with ILD based on m_leftSlider and m_rightSlider values
	int leftVolumeDb = m_leftSlider->value();
	int rightVolumeDb = m_rightSlider->value();
	const auto Nsamples = m_audioData.size();
	std::vector<float> audioData(Nsamples * 2);
	const float factorLeft = 0.7 * std::pow(10.0f, leftVolumeDb / 20.0f);
	const float factorRight = 0.7 * std::pow(10.0f, rightVolumeDb / 20.0f);
	for (int i = 0; i < Nsamples; ++i) {
		audioData[2 * i] = std::clamp(m_audioData[i] * factorLeft, -1.0f, 1.0f);
		audioData[2 * i + 1] = std::clamp(m_audioData[i] * factorRight, -1.0f, 1.0f);
	}
	playAudio(audioData);
}

void SoundLocalizationTeaching::playCombined()
{
	double itd = static_cast<double>(m_itdSlider->value()) / 1e6; // Convert microseconds to seconds
	// Implement the logic to play sound with ILD based on m_leftSlider and m_rightSlider values
	int leftVolumeDb = m_leftSlider->value();
	int rightVolumeDb = m_rightSlider->value();
	const float factorLeft = std::pow(10.0f, leftVolumeDb / 20.0f);
	const float factorRight = std::pow(10.0f, rightVolumeDb / 20.0f);
	std::vector<float> shiftedAudioData = m_audioData; // Copy original audio data
	TimeShiftAudio(shiftedAudioData, itd);
	const auto Nsamples = m_audioData.size();
	std::vector<float> audioData(Nsamples * 2);
	for (int i = 0; i < Nsamples; ++i) {
		audioData[2 * i] = std::clamp(m_audioData[i] * factorLeft * 0.7f, -1.0f, 1.0f);
		audioData[2 * i + 1] = std::clamp(shiftedAudioData[i] * factorRight * 0.7f, -1.0f, 1.0f);
	}
	playAudio(audioData);
}

void SoundLocalizationTeaching::deviceChanged(int index)
{
	QAudioDevice dev = m_deviceBox->itemData(index).value<QAudioDevice>();
	if (dev != m_currentDevice)
	{
		m_currentDevice = dev;
		m_audioSink = std::make_unique<QAudioSink>(m_currentDevice, m_audioFormat);
		m_audioSink->setVolume(0.25f);
	}
}

void SoundLocalizationTeaching::updateAudioDevices()
{
	QSignalBlocker blockUpdates(m_deviceBox);

	m_deviceBox->clear();

	const QList<QAudioDevice> devices = QMediaDevices::audioOutputs();
	for (const QAudioDevice& deviceInfo : devices)
		m_deviceBox->addItem(deviceInfo.description(), QVariant::fromValue(deviceInfo));

	const int currentDeviceIndex = m_deviceBox->findData(QVariant::fromValue(m_currentDevice));
	if (currentDeviceIndex != -1)
	{
		// Select the previous device.
		m_deviceBox->setCurrentIndex(currentDeviceIndex);
	}
	else
	{
		blockUpdates.unblock();

		// Select the default device.
		const QAudioDevice defaultDevice = QMediaDevices::defaultAudioOutput();
		const int defaultDeviceIndex = m_deviceBox->findData(QVariant::fromValue(defaultDevice));
		if (defaultDeviceIndex != -1)
		{
			const int currentIndex = m_deviceBox->currentIndex();
			m_deviceBox->setCurrentIndex(defaultDeviceIndex);
			if (defaultDeviceIndex == currentIndex)
			{
				// The selection did not change, so reinitialize audio explicitly.
				deviceChanged(defaultDeviceIndex);
			}
		}
	}
}

void SoundLocalizationTeaching::loadAudioData()
{
	QString filePath = QFileDialog::getOpenFileName(this, "Open Audio File", "", "Audio Files (*.*)");
	if (!filePath.isEmpty())
	{
		m_audioData.clear();
		QAudioFormat format;
		format.setSampleRate(SAMPLE_RATE);
		format.setChannelCount(1);
		format.setSampleFormat(QAudioFormat::Float);
		auto* decoder = new QAudioDecoder(this);
		connect(decoder, qOverload<QAudioDecoder::Error>(&QAudioDecoder::error),
			this, [this, decoder](QAudioDecoder::Error error) { 
				QMessageBox::critical(this, "Audio Decoder Error", QString("Audio Decoder Error %1 occured\nLoading default sound.").arg(decoder->errorString()));
				if (m_audioData.empty())
				{
					loadDefaultAudioData();
				}
			});
		connect(decoder, &QAudioDecoder::finished, this, [this, decoder]() {
			decoder->deleteLater();
			if (m_audioData.empty())
			{
				QMessageBox::warning(this, "No Audio Data", "No audio data was loaded from the file.");
				loadDefaultAudioData();
			}
			else
			{
				qDebug() << decoder->error();
				QMessageBox::information(this, "Audio Loaded", "Audio data loaded successfully.");
				double duration = static_cast<double>(m_audioData.size()) / SAMPLE_RATE;
				if (duration > MAX_RECOMMENDED_LENGTH)
				{
					QMessageBox::warning(this, "Long Audio File", QString("The loaded audio file is %1 seconds long, which may cause performance issues.").arg(duration, 0, 'f', 1));
				}
				//std::ofstream outFile("loaded_audio_data.raw", std::ios::binary);
				//outFile.write(reinterpret_cast<const char*>(m_audioData.data()), m_audioData.size() * sizeof(float));
			}
			});
		connect(decoder, &QAudioDecoder::bufferReady, this, [this, decoder]() {
			QAudioBuffer buffer = decoder->read();
			auto error = decoder->error();
			if (error != QAudioDecoder::NoError) {
				QMessageBox::critical(this, "Audio Decoder Error", QString("Audio Decoder Error %1 occured").arg(decoder->errorString()));
				return;
			}
			if (buffer.format().channelCount() == 1 && buffer.format().sampleFormat() == QAudioFormat::Float)
			{
				this->m_audioData.insert(m_audioData.end(), buffer.constData<float>(), buffer.constData<float>() + buffer.frameCount());
			}
			else
			{
				QMessageBox::warning(this, "Unsupported Format", "Format conversion failed.");
			}
			});
		decoder->setAudioFormat(format);
		decoder->setSource(QUrl::fromLocalFile(filePath));
		decoder->start();
	}
}

void SoundLocalizationTeaching::showAboutDialog()
{
	QMessageBox::about(this, "About", "<h3>Sound Localization Teaching Application</h3><p>This application is designed to help users understand and practice sound localization techniques.</p>"
	"<p>Copyright (C) 2026 by Christian R Halaszovich</p>"
	"<p>The <a href=\"https://github.com/ChrisHal/SoundLocalizationTeaching\">source code</a> for this application is available under the <a href=\"https://github.com/ChrisHal/SoundLocalizationTeaching/blob/2318b0dea604808e572df1c36c671e0d180e9613/LICENSE.txt\">GPL3 License</a>.</p>");
}
