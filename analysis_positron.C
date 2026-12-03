#include <TFile.h>
#include <TTree.h>
#include <TH1D.h>
#include <TF1.h>
#include <TGraphErrors.h>
#include <TCanvas.h>
#include <TMath.h>
#include <vector>
#include <iostream>

void FitPeak(TH1D* h, double& mu, double& mu_err, double& res_pct, double& res_err) {
    mu = h->GetMean(); mu_err = 0; res_pct = 0; res_err = 0;
    if (h->GetEntries() < 20) return;
    double peak = h->GetBinCenter(h->GetMaximumBin());
    double sigma = h->GetRMS() > 0 ? h->GetRMS() : 1.0;
    TF1 f("fpeak", "gaus", 0, 1);
    for (int it = 0; it < 3; ++it) {
        f.SetRange(peak - 2 * sigma, peak + 2 * sigma);
        f.SetParameters(h->GetMaximum(), peak, sigma);
        h->Fit(&f, "QR0");
        peak = f.GetParameter(1); sigma = std::fabs(f.GetParameter(2));
    }
    h->Fit(&f, "QR");
    mu = f.GetParameter(1); mu_err = f.GetParError(1);
    double sig = std::fabs(f.GetParameter(2)); 
    double sig_err = f.GetParError(2);
    if (mu > 0) {
        res_pct = 100.0 * sig / mu;
        res_err = res_pct * std::sqrt(std::pow(sig_err/sig, 2) + std::pow(mu_err/mu, 2));
    }
}

void ScanOpt(const char* prefix, const char* name, const char* xtitle, std::vector<int> coords) {
    auto gMu = new TGraphErrors();
    auto gRes = new TGraphErrors();
    int pt = 0;
    for (int c : coords) {
        TString fname = Form("%s_%d.root", prefix, c);
        TFile *f = new TFile(fname);
        if (!f || f->IsZombie()) { continue; }
        TTree *t = (TTree*)f->Get("events");
        // Внимание: для позитронов 3 МэВ светосбор будет больше! 
        // Ставим диапазон до 800, чтобы пик не обрезался.
        TH1D *h = new TH1D(Form("h_%s_%d", name, pt), "", 100, -0.5, 800);
        t->Project(h->GetName(), "Npe");
        
        // Для позитронов спектр сложнее (из-за аннигиляции), фит Гаусса может 
        // захватить не тот пик. Смотрим на самый высокий.
        double mu, mu_err, res, res_err;
        FitPeak(h, mu, mu_err, res, res_err);
        
        gMu->SetPoint(pt, c, mu); gMu->SetPointError(pt, 0, mu_err);
        gRes->SetPoint(pt, c, res); gRes->SetPointError(pt, 0, res_err);
        delete h; delete f;
        pt++;
    }
    TCanvas *cC = new TCanvas(Form("c_%s", name), "", 1000, 450);
    cC->Divide(2, 1);
    cC->cd(1); gMu->SetTitle(Form("8 PMT: Positron 3MeV Response vs %s;%s;N_{pe}", name, xtitle)); gMu->SetMarkerStyle(20); gMu->Draw("APL");
    cC->cd(2); gRes->SetTitle(Form("8 PMT: Positron 3MeV Resolution vs %s;%s;#sigma/#mu, %%", name, xtitle)); gRes->SetMarkerStyle(21); gRes->SetMarkerColor(kRed+1); gRes->Draw("APL");
    cC->SaveAs(Form("opt8_pos3MeV_%s.png", name));
}

void analysis_positron() {
    gStyle->SetOptStat(0); gStyle->SetOptFit(1);
    std::vector<int> z_vals;
    for (int i = -250; i <= 250; i += 50) z_vals.push_back(i);
    std::vector<int> r_vals = {0, 40, 80, 120, 160, 200, 240, 280, 320, 360, 380};
    
    ScanOpt("opt8_pos3MeV_z", "z", "Z, mm", z_vals);
    ScanOpt("opt8_pos3MeV_r0", "r0", "r(phi=0), mm", r_vals);
    ScanOpt("opt8_pos3MeV_r45", "r45", "r(phi=45), mm", r_vals);
    std::cout << "Готово! Созданы картинки opt8_pos3MeV_*.png" << std::endl;
}
