#include <QFile>
#include "speech.h"
#include <QElapsedTimer>
#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <cmath>
#include "paths.h"
#ifdef GLAS_PORT
#include "portable.h"
#else
#include <sndfile.h>
#include <samplerate.h>
#endif

Speech::~Speech() {
    stop();
    wait();
    tinyasr_free(model);
}

void Speech::begin(QString lang, QString file, QString hints) {
    language = lang;
    path = file;
    context = hints;
    stopping = false;
    result.clear();
    error.clear();
    start();
}

void Speech::run() {
    error = decode();
}

static QStringList words(QJsonValue value) {
    QStringList list;
    for (auto item : value.toArray()) {
        auto word = item.toObject()["text"].toString();
        if (!word.isEmpty()) list.append(word);
    }
    return list;
}

QString Speech::decode() {
    char err[512]{};
    if (!model) {
        auto dir = resources().toUtf8() + "models/";
        model = tinyasr_load_file(dir+"en-ru-uk.tzf", dir+"silero_vad.onnx", err, sizeof err);
        if (!model) return "Ошибка загрузки TinyASR. " + QString::fromUtf8(err);
        tinyasr_set_threads(model, 4);
    }
    std::unique_ptr<tinyasr_session, decltype(&tinyasr_session_free)> session(
        tinyasr_session_new(model, language.toUtf8(), nullptr, 4, 0, err, sizeof err), tinyasr_session_free);
    if (!session) return QString::fromUtf8(err);
    tinyasr_session_set_context(session.get(), nullptr, context.toUtf8(), nullptr, 0);
    const bool live = path.isEmpty();
    QStringList committed, partial;
    auto update = [&](const char *json) {
        bool changed = false;
        for (auto event : QJsonDocument::fromJson(json).array()) {
            auto obj = event.toObject();
            auto type = obj["type"].toString();
            if (type == "commit" || type == "replace") {
                if (type == "replace") committed.clear();
                committed += words(obj["words"]);
                partial.clear();
            } else if (type == "partial") {
                partial = words(obj["open"]) + words(obj["tail"]);
            } else continue;
            changed = true;
        }
        if (changed) emit preview((committed + partial).join(' '));
    };
#ifdef GLAS_PORT
    auto failure=readAudio(path,stopping,[&](const float *pcm,size_t n){
        if (live) {
            float peak=0;
            for (size_t i=0;i<n;++i) peak=std::max(peak,std::abs(pcm[i]));
            emit level(int(std::min(1.f,peak*4)*100));
        }
        update(tinyasr_session_push(session.get(),pcm,n));
    });
    if (!failure.isEmpty()) return failure;
#else
    if (!live) {
        SF_INFO info{};
        std::unique_ptr<SNDFILE, decltype(&sf_close)> input(
            sf_open(QFile::encodeName(path), SFM_READ, &info), sf_close);
        if (!input || info.channels < 1 || info.channels > 32 || info.samplerate < 1000)
            return "Не удалось открыть аудио. Выберите WAV, MP3, FLAC или OGG.";
        int code = 0;
        std::unique_ptr<SRC_STATE, decltype(&src_delete)> converter(
            src_new(SRC_SINC_FASTEST, 1, &code), src_delete);
        if (!converter) return QString::fromUtf8(src_strerror(code));
        QVector<float> frame(4096*info.channels), mono(4096);
        float out[3200];
        while (!stopping) {
            auto count = sf_readf_float(input.get(),frame.data(),4096);
            if (sf_error(input.get())) return QString::fromUtf8(sf_strerror(input.get()));
            for (int i=0;i<count;++i) {
                float sum=0;
                for (int c=0;c<info.channels;++c) sum+=frame[i*info.channels+c];
                mono[i]=sum/info.channels;
            }
            SRC_DATA block{};
            block.data_in=mono.data();
            block.input_frames=count;
            block.data_out=out;
            block.output_frames=3200;
            block.src_ratio=16000.0/info.samplerate;
            block.end_of_input=count<4096;
            do {
                code=src_process(converter.get(),&block);
                if (code) return QString::fromUtf8(src_strerror(code));
                if (block.output_frames_gen)
                    update(tinyasr_session_push(session.get(),out,block.output_frames_gen));
                block.data_in+=block.input_frames_used;
                block.input_frames-=block.input_frames_used;
            } while (block.input_frames || block.output_frames_gen==block.output_frames);
            if (block.end_of_input) break;
        }
        if (stopping) return "Обработка отменена";
    } else {
        QProcess source;
        source.start("pw-record", {"--raw","--rate=16000","--channels=1","--format=f32","--latency=40ms","-"});
        if (!source.waitForStarted()) return source.errorString();
        QByteArray data;
        QElapsedTimer silence;
        silence.start();
        while (true) {
            if (stopping && source.state() != QProcess::NotRunning) {
                source.terminate();
                if (!source.waitForFinished(400)) {
                    source.kill();
                    source.waitForFinished();
                }
            }
            if (source.state() != QProcess::NotRunning) source.waitForReadyRead(60);
            bool done = source.state() == QProcess::NotRunning;
            auto chunk = source.readAllStandardOutput();
            if (!chunk.isEmpty()) silence.restart();
            data.append(chunk);
            qsizetype offset = 0;
            while (data.size()-offset >= 6400 || (done && data.size()-offset >= 4)) {
                float pcm[1600];
                int n = qMin<qsizetype>(1600, (data.size()-offset)/4);
                memcpy(pcm, data.constData()+offset, n*4);
                offset += n*4;
                {
                    float peak = 0;
                    for (int i=0;i<n;++i) peak = std::max(peak, std::abs(pcm[i]));
                    emit level(int(std::min(1.f,peak*4)*100));
                }
                update(tinyasr_session_push(session.get(), pcm, n));
    
            }
            data.remove(0,offset);
            if (done) break;
            if (silence.elapsed() > 5000) {
                source.kill();
                source.waitForFinished();
                return "Нет сигнала от PipeWire. Проверьте микрофон.";
            }
        }
        if (!stopping)
            return "Микрофон недоступен. " + QString::fromUtf8(source.readAllStandardError()).trimmed().left(180);
    }
#endif
    update(tinyasr_session_finish(session.get()));
    result = committed.join(' ').trimmed();
    return result.isEmpty() ? "Речь не обнаружена" : QString();
}
