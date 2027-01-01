#pragma once
#include "miniaudio.h"
#include <QMutex>
#include <QElapsedTimer>

struct Capture {
    QMutex mutex;
    QByteArray buffer;
    static void receive(ma_device *device,void *,const void *input,ma_uint32 count) {
        auto &self=*static_cast<Capture*>(device->pUserData);
        QMutexLocker lock(&self.mutex);
        if (input) self.buffer.append(static_cast<const char*>(input),count*sizeof(float));
    }
    QByteArray take() {
        QMutexLocker lock(&mutex);
        QByteArray data;
        data.swap(buffer);
        return data;
    }
};

template<class Feed>
QString readAudio(const QString &path,std::atomic_bool &stop,Feed feed) {
    if (!path.isEmpty()) {
        ma_decoder decoder{};
        auto config=ma_decoder_config_init(ma_format_f32,1,16000);
#ifdef Q_OS_WIN
        auto status=ma_decoder_init_file_w(path.toStdWString().c_str(),&config,&decoder);
#else
        auto status=ma_decoder_init_file(path.toUtf8(),&config,&decoder);
#endif
        if (status!=MA_SUCCESS) return "Не удалось открыть WAV, MP3 или FLAC";
        while (!stop) {
            float pcm[3200];
            ma_uint64 n=0;
            status=ma_decoder_read_pcm_frames(&decoder,pcm,3200,&n);
            if (n) feed(pcm,n);
            if (!n || status!=MA_SUCCESS) break;
        }
        ma_decoder_uninit(&decoder);
        if (stop) return "Обработка отменена";
        if (status!=MA_SUCCESS && status!=MA_AT_END) return "Ошибка чтения аудио";
        return {};
    }
    Capture capture;
    ma_device device{};
    auto config=ma_device_config_init(ma_device_type_capture);
    config.capture.format=ma_format_f32;
    config.capture.channels=1;
    config.sampleRate=16000;
    config.dataCallback=Capture::receive;
    config.pUserData=&capture;
    if (ma_device_init(nullptr,&config,&device)!=MA_SUCCESS) return "Микрофон недоступен";
    QElapsedTimer clock;
    clock.start();
    if (ma_device_start(&device)==MA_SUCCESS) {
        while (!stop && clock.elapsed()<5000) {
            QThread::msleep(60);
            auto data=capture.take();
            if (!data.isEmpty()) {
                feed(reinterpret_cast<const float*>(data.constData()),data.size()/sizeof(float));
                clock.restart();
            }
        }
    }
    ma_device_uninit(&device);
    auto tail=capture.take();
    if (!tail.isEmpty()) feed(reinterpret_cast<const float*>(tail.constData()),tail.size()/sizeof(float));
    if (!stop) return "Проверьте разрешение на использование микрофона";
    return {};
}
