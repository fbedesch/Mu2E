#include <TFile.h>
#include <TTree.h>
#include <TObjArray.h>
#include <TAxis.h>
#include <TGraph.h>
#include <TVector.h>
#include <TSpline.h>
#include <TLine.h>
#include <TF1.h>
#include <TCanvas.h>
#include <TStyle.h>
#include <iostream>
#include <vector>
#include "classes/Mu2Edata.h"
#include "classes/LaserConf.h"

std::vector<TSpline3 *>dSplines; // vector with splines
std::vector<Double_t>Xmin;       // Spline limits
std::vector<Double_t>Xmax;       // Spline limits
//
// Functions
//
//
// Test function
//
Double_t SpFun(Double_t *x, Double_t *par)
{
    Int_t iDiode = (Int_t) par[0];
    Double_t fun = dSplines[iDiode]->Eval(x[0]);
    return fun;
}
//
// Fit function
//
Double_t FitFunc(Double_t *x, Double_t *par)
{
//Fit parameters:
//    par[0]= peak hight;
//    par[1]= peak position
//    par[2]= baseline offset
//    par[3]= diode id
//
  Double_t Scale = par[0];
  Double_t TimeOffSet = par[1];
  Double_t PedOffSet  = par[2];
  Int_t id = (Int_t)par[3];
  //
  Double_t t = x[0]-TimeOffSet;
  Double_t fun;
  if(t >= Xmin[id] && t<= Xmax[id]){
    fun = Scale*dSplines[id]->Eval(t);
  }else {
      fun = 0.0;
  }
  fun += PedOffSet;
  return fun;
}
//
// Main program
//
void DiodeFit(TString fName, Int_t Opt)
{
    //
    // Input:
    // Opt = 0 Binary (default)
    // Opt = 1 ART
    Mu2Edata data(fName, Opt);
    //LaserConf LC(&data);
    LaserConf *LC = new LaserConf(&data);
    //
    // Read splines
    //
    TString splineFile = "./data/DiodeSplines2.root";
    TFile template_file(splineFile, "READ");
    if (!template_file.IsOpen()){
        std::cout << splineFile <<  " NOT FOUND" << std::endl;
        exit(0);
    }
    else{
        std::cout << "LOADING SPLINES FROM " << splineFile << std::endl;
    }
    //
    // Load spline in vector
    //
    Int_t nD = LC->GetNdiodes();         // Get number of diodes

    for(Int_t id=0; id<nD; id++){
        TString Spline_Name = Form("h_mean_%d",id);
        dSplines.push_back((TSpline3*)template_file.Get(Spline_Name.Data()));
        if(dSplines[id])std::cout<<"TSpline "<<Spline_Name<<" loaded"<<std::endl;
        else std::cout<<"Failed loading spline: "<<Spline_Name<<std::endl;
        Xmin.push_back(dSplines[id]->GetXmin());
        Xmax.push_back(dSplines[id]->GetXmax());
        std::cout<<"Spline "<<id<<": Xmin= "<<Xmin[id]<<", Xmax= "<<Xmax[id]<<std::endl;
    }
    //
    // Check splines
    //
    TCanvas *CspF = new TCanvas("CspF","Show splines nr.  0- 9", 100,100,2500,1000);
    CspF->Divide(5,2);
    TCanvas *CspL = new TCanvas("CspL","Show splines nr. 10-19", 200,200,2500,1000);
    CspL->Divide(5,2);
    //
    std::vector<TF1 *>fSpline;
    for(Int_t id=0; id<nD; id++){
        TString fSpID  = Form("fSpline_%d",id);
        fSpline.push_back(new TF1(fSpID,SpFun,Xmin[id],Xmax[id],1));
        fSpline[id]->SetNpx(1000);
        TString fSpName = Form("Spline for diode %d",id);
        fSpline[id]->SetName(fSpName);
        //
        if(id <10){
            CspF->cd(id+1);
        }else{
            CspL->cd(id-9);
        }
        fSpline[id]->SetParameter(0,(Double_t) id);
        fSpline[id]->Draw();
    }
    //
    // Define fitting functions
    //
    std::vector<TF1 *>sFit;
    std::vector<TString> sFname(nD);
    for(Int_t i=0; i<nD; i++){
        sFname[i] = Form("sFit%d",i);
        // Version with splines
        sFit.push_back(new TF1(sFname[i],FitFunc,0.,60.,4));
        sFit[i]->SetNpx(1000);
        sFit[i]->SetParameter(0,2800.); // peak hight
        sFit[i]->SetParameter(1,17);    // peak position
        sFit[i]->SetParameter(2,2100);  // baseline
        sFit[i]->SetParameter(3,(Double_t) i);  // diode id
        sFit[i]->SetParName(0,"Peak");
        sFit[i]->SetParName(1,"tMax");
        sFit[i]->SetParName(2,"Pedestal");
        sFit[i]->SetParName(3,"Diode ID");
        sFit[i]->FixParameter(3,(Double_t) i);
    }
    //
    // Setup lines
    //
    std::vector<TLine *>Hline(nD);
    std::vector<TLine *>Vline(nD);
    //
    //
    // Main event loop
    //
    //*********************************************************************
    // Process and fit waveforms
    //*********************************************************************
    //
    //
    // Setup graphs for Waveforms
    std::vector<TGraph *>g_Wave(nD);
    TCanvas *CgrF = new TCanvas("CgrF","Spline fits nr.  0- 9", 100,100,2500,1000);
    CgrF->Divide(5,2);
    TCanvas *CgrL = new TCanvas("CgrL","Spline fits nr. 10-19", 200,200,2500,1000);
    CgrL->Divide(5,2);
    //
    // Main event loop
    //
    TTree *tree = data.GetTree();
    Long64_t nentries = (Int_t) tree->GetEntries();
    std::cout<<"Nentries= "<<nentries<<std::endl;
    Int_t Nev = 0;                              // Selected event count
    const Int_t MaxL = 100;                     // Max waveform length
    for (Long64_t i = 0; i < nentries; ++i) {
        tree->GetEntry(i);                  // Access entry
        Int_t Nhits = data.GetNhits();
        //
        // Select laser events
        //
        if(Nhits > LC->fMinHits){
            // Get laser reference correction
            Double_t meanD;
            Double_t meanT;
            Int_t NrD = LC->GetPINref(Nhits, meanD, meanT);
            if(LC->fnSel > LC->fMinHits && NrD>0){       // Laser events in time window and laser signal
                Int_t Length;          // Hit length
                Int_t First;           // Hit start
                Int_t Board;           // Board number
                Int_t Chan;            // Channel number
                //
                // Loop on hits and fill data arrays
                //
                for(Int_t k=0; k<Nhits; k++){   // Loop over hits in event
                    Board = data.GetBoardID(k);
                    Chan  = data.GetChanID(k);
                    Int_t iDiode = LC->GetDiode(Board, Chan);
                    //==============================
                    // Select and process diode data
                    //==============================
                    //
                    if(iDiode >= 0 && iDiode < nD){
                        First  = data.GetFirstsample(k);     // Wave start
                        Length = data.GetNofsamples(k);      // Wave length
                        Double_t BaseLine;
                        Double_t BaseSigma;
                        data.BaselineCalc(k,BaseLine,BaseSigma);
                        std::cout<<"Diode "<<iDiode<<" has baseline = "<<BaseLine<<std::endl;
                        Double_t WaveData[MaxL];
                        Double_t WaveChan[MaxL];
                        for(Int_t j=First; j<First+Length; j++){   // Load waveform arrays
                            WaveChan[j-First] = (Double_t) (j-First);
                            WaveData[j-First] = (Double_t)data.GetADC(j);
                        }
                        g_Wave[iDiode] = new TGraph(Length,WaveChan,WaveData);
                        TString gTitle = Form("Diode nr. %d",iDiode);
                        g_Wave[iDiode]->SetTitle(gTitle);
                        //=============================================
                        // Process and fit waveforms
                        //=============================================
                        if(iDiode < 10){
                            CgrF->cd(iDiode+1); gStyle->SetOptFit(1111);
                        }else{
                            CgrL->cd(iDiode-9); gStyle->SetOptFit(1111);
                        }
                        g_Wave[iDiode]->Draw("APL");
                        g_Wave[iDiode]->Fit(sFname[iDiode],"R","",0.0,(Double_t) Length);
                        Double_t PkMax = sFit[iDiode]->GetParameter(0);   // peak hight
                        Double_t tvMax = sFit[iDiode]->GetParameter(1);   // peak position
                        Double_t qBase = sFit[iDiode]->GetParameter(2);   // Baseline
                        Hline[iDiode] = new TLine(0.0,qBase,(Double_t) Length, qBase);
                        Hline[iDiode]->SetLineColor(kBlue);
                        Hline[iDiode]->Draw("SAME");
                        Vline[iDiode] = new TLine(tvMax,qBase,tvMax, PkMax+qBase);
                        Vline[iDiode]->SetLineColor(kGreen);
                        Vline[iDiode]->Draw("SAME");
                        gPad->Modified();
                        gPad->Update();
                    } // End Diode selection
                } // End loop on hits
                //
                // User interface
                //
                std::cout<<"New event? (Y/N)"<<std::endl;
                TString resp;
                std::cin>>resp;
                if(resp == "N" || resp == "n") return;
                for(Int_t k=0; k<nD; k++){
                    delete g_Wave[k];
                    g_Wave[k] = nullptr;
                    delete Hline[k]; Hline[k] = nullptr;
                    delete Vline[k]; Vline[k] = nullptr;
                }
            } //End laser sub-selection
        } // End laser selection
    } // End loop on events
}
