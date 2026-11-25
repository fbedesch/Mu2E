#include <TFile.h>
#include <TTree.h>
#include <TVector3.h>
#include <TObjArray.h>
#include <TStyle.h>
#include <TGraph.h>
#include <TCanvas.h>
#include <TLine.h>
#include <iostream>
#include "classes/Mu2Edata.h"
#include "classes/LaserConf.h"

//
// Program to generate templates for Diodes
// Templates have peak position at 0 and are defined in range [-20,80]
// a value of 0 can be assumed outside this range.
//
// 3 point Lagrange interpolation
//
Double_t Lagrange3(TVector3 y, TVector3 x, Double_t t)
{
	Double_t Sum = 0.0;
	for(Int_t i=0; i<3; i++){
		Double_t Sij;
		switch (i){
			case 0:
				Sij = y(0)*(t-x(1))*(t-x(2))/((x(0)-x(1))*(x(0)-x(2)));
				break;
			case 1:
				Sij = y(1)*(t-x(0))*(t-x(2))/((x(1)-x(0))*(x(1)-x(2)));
				break;
			case 2:
				Sij = y(2)*(t-x(0))*(t-x(1))/((x(2)-x(0))*(x(2)-x(1)));
				break;
		}
		Sum += Sij;
	}
	return Sum;
}
//
void MakeDiodeTemp(TString fName, Int_t Opt)
{
    //
    //*********************************************************************
    // Open data  file and configure data access
    //*********************************************************************
    //
    // Opt = 0 Binary (default)
    // Opt = 1 ART
    Mu2Edata data(fName, Opt);
    LaserConf LC(&data);
    //
    // Open and get cumulative plots
    // Open cumulative histogram file
    TFile *fCum = new TFile("./data/DiodeCumulatives.root","READ");
    if (!fCum || fCum->IsZombie()) {
        std::cerr << "Error opening file!"<<"./data/DiodeDerivatives.root" << std::endl;
        return;
    }
    //
    //*********************************************************************
    // Load Cumulative histograms
    //*********************************************************************
    Int_t nD = LC.GetNdiodes();
    std::vector<TH1D *>hd(nD);
    for(Int_t i=0; i<nD; i++){
        TString Hist = Form("fh_PkInt_%d_cumulative",i);
        hd[i] = (TH1D *)fCum->Get(Hist);
        hd[i]->SetDirectory(nullptr);   // Make permanent
    }
    fCum->Close();
    //
    // Check cumulative readout
    TCanvas *C = new TCanvas("C","Check read cumulatives",10,10,1000,1000);
    C->Divide(2,2);
    for(Int_t i=0; i<4; i++){
        C->cd(i+1);
        hd[i]->Draw();
    }
    //*********************************************************************
    // Setup working histograms
    //*********************************************************************
    std::vector<TH1D *>h_mean(nD);  // Mean of waveform shape
    std::vector<TH1D *>h_freq(nD);  // Counts/bin
    std::vector<TH1D *>h_pos(nD);   // Peak position estimate
    Double_t qMin = -20.;
    Double_t qMax =  80.;
    Int_t nBins = 5*(Int_t)(qMax-qMin);
    for(Int_t i=0; i<nD; i++){
        TString h_mean_ID = Form("h_mean_%d",i);
        TString h_mean_Title = Form("Mean shape of diode %d",i);
        h_mean[i] = new TH1D(h_mean_ID,h_mean_Title,nBins,qMin,qMax);
        TString h_freq_ID = Form("h_freq_%d",i);
        TString h_freq_Title = Form("Nr entries in bin for diode %d",i);
        h_freq[i] = new TH1D(h_freq_ID,h_freq_Title,nBins,qMin,qMax);
        TString h_pos_ID = Form("h_ps_%d",i);
        TString h_pos_Title = Form("Check peak position for diode %d",i);
        h_pos[i] = new TH1D(h_pos_ID,h_pos_Title,10,0.,2.);
        h_pos[i]->SetMinimum(0.0);
    }
    //*********************************************************************
    // Fill working histograms
    //*********************************************************************
    //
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
        //std::cout<<"Event nr. "<<i<<", Nhits = "<<Nhits<<std::endl;
        //
        // Select laser events
        //
        if(Nhits > LC.fMinHits){
            // Get laser reference correction
            Double_t meanD;
            Double_t meanT;
            Int_t NrD = LC.GetPINref(Nhits, meanD, meanT);
            if(LC.fnSel > LC.fMinHits && NrD>0){       // Laser events in time window and laser signal
                Nev++;
                if(Nev%1000 == 0)std::cout<<"MakeTemp: processing event "<<Nev
                    <<", Nhits = "<<Nhits<<", Selected hits = "<<LC.fnSel<<std::endl;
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
                    Int_t iDiode = LC.GetDiode(Board, Chan);
                    //==============================
                    // Select and process diode data
                    //==============================
                    //
                    if(iDiode >= 0 && iDiode < nD){
                        First  = data.GetFirstsample(k);     // Wave start
                        Length = data.GetNofsamples(k);      // Wave length
                        //std::cout<<"Processing waveform for diode: "<<iDiode<<std::endl;
                        Double_t BaseLine; Double_t BaseSigma;
                        data.BaselineCalc(k,BaseLine,BaseSigma);
                        Double_t WaveData[MaxL];
                        Double_t WaveChan[MaxL];
                        for(Int_t i=0; i<MaxL; i++){WaveData[i] = 0; WaveChan[i] = -999.;}
                        //
                        // Peak interpolation
                        Int_t tMax   = data.GetPeakpos(k);    // Highest bin position
                        Int_t tLeft  = tMax-1;
                        Int_t tRight = tMax+1;
                        Double_t Pk0   = (Double_t) data.GetPeakval(k)-BaseLine;            // Highest bin value
                        Double_t PkMin = (Double_t) data.GetADC(First + tLeft) -BaseLine;   // Value left of highest
                        Double_t PkMax = (Double_t) data.GetADC(First + tRight)-BaseLine;   // Value right of highest
                        Double_t PkInt = 2.*TMath::ATan((Pk0-PkMin)/(Pk0-PkMax))/TMath::Pi();
                        Int_t xBin = hd[iDiode]->FindBin(PkInt);
                        Double_t yBin = (Double_t)hd[iDiode]->GetBinContent(xBin);
                        Double_t PkPos = (tRight-tLeft)*yBin+tLeft;
                        h_pos[iDiode]->Fill(PkPos-tLeft);
                        for(Int_t j=First; j<First+Length; j++){   // Load waveform arrays
                            WaveChan[j-First] = (Double_t) (j-First)-PkPos;
                            WaveData[j-First] = ((Double_t)data.GetADC(j)-BaseLine);
                        }
                        //=============================================
                        // Process waveforms
                        //=============================================
                        //
                        // Normalize to area
                        Double_t Area = 0.;
                        for(Int_t i=0; i<MaxL; i++) Area += WaveData[i];
                        for(Int_t i=0; i<MaxL; i++) WaveData[i] /= Area;
                        for(Int_t i=1; i<=nBins; i++){
                            Double_t tVal = h_mean[iDiode]->GetBinCenter(i);    // Time value
                            Int_t iBin = 0;                                     // Search data boundary
                            for(Int_t j=0; j<MaxL; j++){                        // find lower index
                                if(tVal > WaveChan[j] && WaveChan[j] != -999.)iBin = j;
                            }
                            if(iBin == 0) iBin = 1;             // Avoid lower boundary
                            if(iBin == MaxL-1) iBin = MaxL-2;   // Avoid higher boundary
                            Double_t N = (Double_t)h_freq[iDiode]->GetBinContent(i);
                            Double_t y = (Double_t)h_mean[iDiode]->GetBinContent(i);
                            Double_t qmin = WaveData[iBin-1];
                            Double_t tmin = WaveChan[iBin-1];
                            Double_t qcen = WaveData[iBin];
                            Double_t tcen = WaveChan[iBin];
                            Double_t qmax = WaveData[iBin+1];
                            Double_t tmax = WaveChan[iBin+1];
                            //Double_t q = qmin + (qmax-qmin)*(tVal-tmin)/(tmax-tmin);
                            TVector3 qin(qmin,qcen,qmax);
                            TVector3 tin(tmin,tcen,tmax);
                            Double_t q = Lagrange3(qin, tin, tVal);
                            Double_t ynew = q/(N+1)+(N/(N+1))*y;
                            //
                            h_freq[iDiode]->Fill(tVal, 1.);
                            h_mean[iDiode]->SetBinContent(i,ynew);
                        } // End loop on bins
                    } // End if on diode selection
                } // End loop on hits
            } // End if on second fSel selection
        } // End if on first N hit selection
    } // End event loop
    //
    //******************************************
    // Make and store splines
    //******************************************
    //
    TFile *fileSP = new TFile("./data/DiodeSplines2.root","RECREATE");
    std::vector<TSpline3 *>Spld(nD);
    for(Int_t id=0; id<nD; id++){
        // Normalize to maximum
        Int_t bin0 = h_mean[id]->FindBin(0.0);
        Double_t yMax = h_mean[id]->GetBinContent(bin0);
        h_mean[id]->Scale(1./yMax);
        TSpline3 *Spl = new TSpline3(h_mean[id]);
        Double_t yPeak = Spl->Eval(0.0);
        h_mean[id]->Scale(1./yPeak);
        delete Spl;   Spl = nullptr;
        TString SpName = Form("Spl_%d",id);
        Spld[id] = new TSpline3(h_mean[id]);
        //std::cout<<"Spline3 of diode "<<id<<" has value "<<Spld[id]->Eval(0.0)<<" at 0.0"<<std::endl;
        Spld[id]->Write();
    }
    fileSP->Close();
    //
    //******************************************
    //  Plot some average  waveforms
    //******************************************
    //
    TCanvas *Cnv1 = new TCanvas("Cnv1","Waveforms 0-3",50,50,1000,1000);
    Cnv1->Divide(2,2);
    TCanvas *Cnv2 = new TCanvas("Cnv2","frequencies 0-3",100,100,1000,1000);
    Cnv2->Divide(2,2);
    TCanvas *Cnv3 = new TCanvas("Cnv3","Check peak position 0-3",150,150,1000,1000);
    Cnv3->Divide(2,2);
    for(Int_t id=0; id<4; id++){
        Cnv1->cd(id+1); //gPad->SetLogy(1);
        h_mean[id]->Draw("HIST");
        Spld[id]->Draw("SAME");
        Cnv2->cd(id+1); //gPad->SetLogy(1);
        h_freq[id]->Draw();
        Cnv3->cd(id+1); gStyle->SetOptStat(111111);
        h_pos[id]->Draw();
    }
}
