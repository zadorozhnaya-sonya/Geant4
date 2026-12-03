#include <TFile.h>
#include <TTree.h>
#include <TH1D.h>
#include <TCanvas.h>
#include <iostream>

void analysis_task5_single() {
    // Имя файла, который вы получили после запуска последнего макроса
    // (Убедитесь, что оно совпадает с тем, что вы задали в /analysis/setFileName)
    const char* filename = "task5_opt_14pmt.root"; 

    TFile *f = new TFile(filename);
    if (!f || f->IsZombie()) {
        std::cout << "Ошибка: Файл " << filename << " не найден!" << std::endl;
        return;
    }

    TTree *t = (TTree*)f->Get("events");
    if (!t) {
        std::cout << "Ошибка: Дерево 'events' не найдено!" << std::endl;
        return;
    }

    // Создаем гистограмму
    TH1D *h = new TH1D("h_opt", "14 PMT (1 Center + 6 Ring); N_{pe}; События", 100, 0, 800);
    t->Project("h_opt", "Npe");

    // Считаем параметры
    double mean = h->GetMean();
    double rms = h->GetRMS();
    double res = (rms / mean) * 100.0;

    // Вывод в консоль
    std::cout << "========================================================" << std::endl;
    std::cout << " РЕЗУЛЬТАТЫ ДЛЯ ОПТИМАЛЬНОЙ КОНФИГУРАЦИИ (14 PMT)" << std::endl;
    std::cout << "========================================================" << std::endl;
    std::cout << " Средний отклик (Mean): " << mean << " Npe" << std::endl;
    std::cout << " Среднеквадратичное отклонение (RMS): " << rms << " Npe" << std::endl;
    std::cout << " Однородность (RMS/Mean): " << res << " %" << std::endl;
    std::cout << "========================================================" << std::endl;

    // Отрисовка
    TCanvas *c = new TCanvas("c", "Optimal Config", 800, 600);
    h->SetLineColor(kBlue);
    h->SetLineWidth(2);
    h->Draw();

    // Сохранение картинки
    c->SaveAs("task5_opt_14pmt_plot.png");
    std::cout << "График сохранен как task5_opt_14pmt_plot.png" << std::endl;
}
