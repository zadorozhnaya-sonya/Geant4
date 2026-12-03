#include <TFile.h>
#include <TTree.h>
#include <TH1D.h>
#include <TCanvas.h>
#include <TF1.h>
#include <iostream>

void analysis_task4() {
    // Открываем файл, созданный Geant4
    TFile *f = new TFile("task4_uniform_pos3MeV.root");
    if (!f || f->IsZombie()) { 
        std::cout << "Ошибка: Файл task4_uniform_pos3MeV.root не найден!" << std::endl; 
        return; 
    }
    
    TTree *t = (TTree*)f->Get("events");
    if (!t) {
        std::cout << "Ошибка: Дерево 'events' не найдено!" << std::endl;
        return;
    }

    // Гистограмма: 100 бинов, от 0 до 1000 Npe
    TH1D *h = new TH1D("h_task4", "Равномерное облучение e+ 3 MeV; N_{pe}; События", 100, 0, 1000);
    t->Project("h_task4", "Npe");

    // Статистические параметры
    double mean = h->GetMean();
    double rms = h->GetRMS();
    double res_pct = (rms / mean) * 100.0;

    // Вывод в консоль
    std::cout << "==========================================" << std::endl;
    std::cout << "РЕЗУЛЬТАТЫ ЗАДАНИЯ 4 (e+ 3 MeV):" << std::endl;
    std::cout << "Средний отклик детектора: " << mean << " ф.э. (Npe)" << std::endl;
    std::cout << "Среднеквадратичное отклонение (RMS): " << rms << " ф.э." << std::endl;
    std::cout << "Разрешение (RMS/Mean): " << res_pct << " %" << std::endl;
    std::cout << "==========================================" << std::endl;

    // Отрисовка
    TCanvas *c = new TCanvas("c_task4", "Task 4", 800, 600);
    h->SetLineColor(kMagenta+2);
    h->SetLineWidth(2);
    h->Draw();

    // Сохранение картинки
    c->SaveAs("task4_uniform_pos3MeV_plot.png");
}
