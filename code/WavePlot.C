#include <TFile.h>
#include <TTree.h>
#include <TObjArray.h>
#include <TGraph.h>
#include <TCanvas.h>
#include <TLine.h>
#include <iostream>
#include "classes/Mu2Edata.h"
#include "classes/LaserConf.h"

void WavePlot(TString fName, Int_t Opt)
{
    //
    // Open data  file and configure data access
    //
    // Opt = 0 Binary (default)
    // Opt = 1 ART
    Mu2Edata data(fName, Opt);
    LaserConf *LC = new LaserConf();
    //
    // Open and get cumulative plots
    TFile *fCum = new TFile("./data/DiodeCumulatives.root","READ");
    Int_t nD = LC->GetNdiodes();
    TH1D **hd = new TH1D*[nD];
    for(Int_t i=0; i<nD; i++){
        TString Hist = Form("fh_PkInt_%d_cumulative",i);
        hd[i] = (TH1D *)fCum->Get(Hist);
    }
    //
    // Test
    TCanvas *C = new TCanvas("C","test read cumulatives",10,10,1000,1000);
    C->Divide(2,2);
    for(Int_t i=0; i<4; i++){
        C->cd(i+1);
        hd[i]->Draw();
        gPad->Modified();
        gPad->Update();
    }
    //
    // Setup graphs for Waveforms
    const Int_t MinHit = 2650;
    const Int_t Ngraph = 8;
    TGraph *g_Wave[Ngraph];
    //
    //
    // Main event loop
    //
    TTree *tree = data.GetTree();
    Long64_t nentries = (Int_t) tree->GetEntries();
    std::cout<<"Nentries= "<<nentries<<std::endl;
    for (Long64_t i = 0; i < nentries; ++i) {
        tree->GetEntry(i);                  // Access entry
        Int_t Nhits = data.GetNhits();
        std::cout<<"Event nr. "<<i<<", Nhits = "<<Nhits<<std::endl;
        if(Nhits > MinHit){                // Select only events with MinHit hits
            std::vector<Double_t *>WaveCh(Ngraph);
            std::vector<Double_t *>WaveDt(Ngraph);
            Int_t Length[Ngraph];           // Hit length
            Int_t First [Ngraph];           // Hit start
            Int_t Board;                   // Board number
            Int_t Chan;                    // Channel number
            TString Title[Ngraph];          // Graph titles
            const Int_t MaxL = 100;
            for(Int_t k=0; k<Nhits; k++){   // Loop over hits in event
                Board = data.GetBoardID(k);
                Chan  = data.GetChanID(k);
                Int_t iDiode = LC->GetDiode(Board, Chan);
                if(iDiode >= 0 && iDiode < Ngraph){
                    First [iDiode] = data.GetFirstsample(k);     // Wave start
                    Length[iDiode] = data.GetNofsamples(k);      // Wave length
                    Int_t Peak = data.GetPeakpos(k);             // Peak position
                    Title [iDiode] = Form("Diode %d: Board %d - Channel %d", iDiode, Board, Chan);
                    std::cout<<"Processing waveform: "<<Title[iDiode]<<std::endl;
                    Double_t BaseLine; Double_t BaseSigma;
                    data.BaselineCalc(k,BaseLine,BaseSigma);
                    Double_t *WaveData = new Double_t[MaxL];
                    Double_t *WaveChan = new Double_t[MaxL];
                    for(Int_t i=0; i<MaxL; i++){WaveData[i] = 0; WaveChan[i] = 0;}
                    //
                    // Peak interpolation
                    Int_t tMax   = data.GetPeakpos(k);    // Highest bin position
                    Int_t tLeft  = tMax-1;
                    Int_t tRight = tMax+1;
                    Double_t Pk0  = (Double_t) data.GetPeakval(k)-BaseLine;    // Highest bin value
                    std::cout<<"Diode: "<<iDiode<<", First= "<<First[iDiode]<<", Length= " <<Length[iDiode]<<", Peak position = "<<Peak<<", Peak size= "<<Pk0<<std::endl;
                    Double_t PkMin = (Double_t) data.GetADC(First[iDiode] + tLeft)-BaseLine;   // Value left of highest
                    Double_t PkMax = (Double_t) data.GetADC(First[iDiode] + tRight)-BaseLine;  // Value right of highest
                    Double_t PkInt = 2.*TMath::ATan((Pk0-PkMin)/(Pk0-PkMax))/TMath::Pi();
                    Int_t xBin = hd[iDiode]->FindBin(PkInt);
                    Double_t yBin = (Double_t)hd[iDiode]->GetBinContent(xBin);
                    Double_t PkPos = (tRight-tLeft)*yBin+tLeft;
                    for(Int_t j=First[iDiode]; j<First[iDiode]+Length[iDiode]; j++){   // Load waveform arrays
                        WaveChan[j-First[iDiode]] = (Double_t) (j-First[iDiode])-PkPos;
                        WaveData[j-First[iDiode]] = ((Double_t)data.GetADC(j)-BaseLine)/Pk0;
                    }
                    WaveCh[iDiode] = WaveChan;     // Store waveform
                    WaveDt[iDiode] = WaveData;
                }
            } // End loop on hits
            //
            //  Plot 8 waveforms
            //
            TCanvas *Cnv1 = new TCanvas("Cnv1","Waveforms 0-3",50,50,1000,1000);
            Cnv1->Divide(2,2);
            TCanvas *Cnv2 = new TCanvas("Cnv2","Waveforms 4-7",100,100,1000,1000);
            Cnv2->Divide(2,2);
            TLine *l0[Ngraph];
            for(Int_t id=0; id<Ngraph; id++){
                std::cout<<"Diode: "<<id<<", array length = "<<Length[id]<<std::endl;
                Double_t *WaveChan = WaveCh[id];
                Double_t *WaveData = WaveDt[id];
                for(Int_t i=15; i<20; i++){
                    std::cout<<"Diode "<<id<<", ch= "<<WaveChan[i]<<", Dat= "<<WaveData[i]
                    <<std::endl;
                }
                g_Wave[id] = new TGraph(Length[id],WaveChan,WaveData);
                g_Wave[id]->SetTitle(Title[id]);
                l0[id] = new TLine(0.0,0.0,0.0,1.0);
                if(id<4){
                    Cnv1->cd(id+1); //gPad->SetLogy(1);
                    g_Wave[id]->Draw();
                    l0[id]->Draw("SAME");
                    gPad->Modified();
                    gPad->Update();
                }else{
                    Cnv2->cd(id-3); //gPad->SetLogy(1);
                    g_Wave[id]->Draw();
                    l0[id]->Draw("SAME");
                    gPad->Modified();
                    gPad->Update();
                }
            }
            //
            // User interface
            //
            std::cout<<"New event? (Y/N)"<<std::endl;
            TString resp;
            std::cin>>resp;
            if(resp == "N" || resp == "n"){
                fCum->Close();
                return;
            }
            for(Int_t k=0; k<Ngraph; k++){
                delete g_Wave[k];
                g_Wave[k] = nullptr;
            }
        } // End if Nhits
    } // End event loop
}
