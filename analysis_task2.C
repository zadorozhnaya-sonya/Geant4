#include <TFile.h>
#include <TTree.h>
#include <TH1D.h>
#include <TCanvas.h>
#include <iostream>

void analysis_task2() {
    // Открываем файл, созданный макросом Geant4
    TFile *f = new TFile("task2_uniform_e_1MeV.root");
    if (!f || f->IsZombie()) { 
        std::cout << "Ошибка: Файл task2_uniform_e_1MeV.root не найден!" << std::endl; 
        return; 
    }
    
    TTree *t = (TTree*)f->Get("events");
    if (!t) {
        std::cout << "Ошибка: Дерево 'events' не найдено в файле!" << std::endl;
        return;
    }

    // Создаем гистограмму. 
    // Так как светосбор большой (до 500+), задаем диапазон от 0 до 800
    TH1D *h = new TH1D("h_uniform", "Равномерное облучение мишени e- 1 MeV; N_{pe}; События", 100, 0, 800);
    
    // Заполняем гистограмму данными из ветки Npe
    t->Project("h_uniform", "Npe");

    // Считаем статистические параметры
    double mean = h->GetMean();
    double rms = h->GetRMS();
    
    // Энергетическое разрешение для объемного источника
    double res_pct = (rms / mean) * 100.0;

    // Выводим результаты в консоль
    std::cout << "==========================================" << std::endl;
    std::cout << "РЕЗУЛЬТАТЫ ЗАДАНИЯ 2:" << std::endl;
    std::cout << "Средний отклик детектора: " << mean << " ф.э. (Npe)" << std::endl;
    std::cout << "Среднеквадратичное отклонение (RMS): " << rms << " ф.э." << std::endl;
    std::cout << "Разрешение (RMS/Mean): " << res_pct << " %" << std::endl;
    std::cout << "==========================================" << std::endl;

    // Рисуем гистограмму
    TCanvas *c = new TCanvas("c_task2", "Task 2", 800, 600);
    h->SetLineColor(kBlue+1);
    h->SetLineWidth(2);
    h->Draw();

    // Опционально: сохранить картинку
    c->SaveAs("task2_uniform_distribution.png");
}
