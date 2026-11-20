#include "j_ultrapeak.h"
#include "TStyle.h"

int Ultrapeak::Ultra_iterator = 0;
unsigned short Ultrapeak::gMaxPeaks = 10;


////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////  TF1 assisting functions/  //////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////////////

TF1* Ultrapeak::PrepareTF1(double range1,double range2,int n,int backmode,bool twogaus){
    stringstream ss;
    ss<<"UltP"<<Ultra_iterator;
    Ultra_iterator++;
    
    Ultrapeak fPeakFunc(n,1,backmode,twogaus);
	TF1 *fUlt = new TF1(ss.str().c_str(),fPeakFunc,range1,range2,NparFromN(n));
    fPeakFunc.NameParam(fUlt);
    fPeakFunc.FixUnusedParam(fUlt);

    return fUlt;
}

void Ultrapeak::NameParam(TF1* t){
    NameParam(t,N,cBits);
}

void Ultrapeak::NameParam(TF1* t,int bm,bool tg){
    TransientBitsClass<long> bits;
    bits.SetBit(kPeaks,1);
    bits.SetBit(kBack,!(cBackTypeN==bm));
    bits.SetBit(kStep,Step(bm));
    bits.SetBit(kPol0,Pol0(bm));
    bits.SetBit(kPol1,Pol1(bm));
    bits.SetBit(kPol2,Pol2(bm));
    bits.SetBit(k2Gaus,tg);
    bits.SetBit(kCentTrue,0);
    NameParam(t,NfromTF1(t),bits);
}

void Ultrapeak::NameParam(TF1* fPeakFunc,int n,TransientBitsClass<long>& bits){
    fPeakFunc->SetParName(gUltraPol0,("na"+std::to_string(gUltraPol0)).c_str());
    fPeakFunc->SetParName(gUltraPol1,("na"+std::to_string(gUltraPol1)).c_str());
    fPeakFunc->SetParName(gUltraStep,("na"+std::to_string(gUltraStep)).c_str());
    fPeakFunc->SetParName(gUltraOffsetOrPol2,("na"+std::to_string(gUltraOffsetOrPol2)).c_str());
    fPeakFunc->SetParName(gUltraTGWR,("na"+std::to_string(gUltraTGWR)).c_str());
    fPeakFunc->SetParName(gUltraTGHR,("na"+std::to_string(gUltraTGHR)).c_str());
	fPeakFunc->SetParName(gPeakSigma,("na"+std::to_string(gPeakSigma)).c_str());
	fPeakFunc->SetParName(gPeakDecay,("na"+std::to_string(gPeakDecay)).c_str());
	fPeakFunc->SetParName(gPeakSharing,("na"+std::to_string(gPeakSharing)).c_str());
    
    if(bits.TestBit(kPeaks)||bits.TestBit(kStep)){
        fPeakFunc->SetParName(gPeakSigma,"Sigma");
        if(!bits.TestBit(kDecOff)){
            fPeakFunc->SetParName(gPeakDecay,"Decay");
            fPeakFunc->SetParName(gPeakSharing,"Sharing");
        }
    }
    
    if(bits.TestBit(kBack)){
        fPeakFunc->SetParName(gUltraPol0,"Pol0");
        if(!bits.TestBit(kPol0)){
            fPeakFunc->SetParName(gUltraPol1,"Pol1");
            if(bits.TestBit(kPol1))fPeakFunc->SetParName(gUltraOffsetOrPol2,"Pol1Offset");
            else fPeakFunc->SetParName(gUltraOffsetOrPol2,"Pol2");
        }
        if(bits.TestBit(kStep))fPeakFunc->SetParName(gUltraStep,"Bkgd Step");
    }
    
    if(bits.TestBit(k2Gaus)){
		fPeakFunc->SetParName(gUltraTGWR,"SigmaRatio");
		fPeakFunc->SetParName(gUltraTGHR,"TGHRatio");
	}
	
	for(auto i=0;i<n;i++){
        if(bits.TestBit(kPeaks)||bits.TestBit(kStep)){
            stringstream ss; ss<<i;
            fPeakFunc->SetParName(gPeakNC(i),("Peak "+ss.str()).c_str());
            if(bits.TestBit(PBits(i)))fPeakFunc->SetParName(gPeakNH(i),("Ratio "+ss.str()).c_str());
            else fPeakFunc->SetParName(gPeakNH(i),("Height "+ss.str()).c_str());
        }else{
            fPeakFunc->SetParName(gPeakNC(i),("na"+std::to_string(gPeakNC(i))).c_str());
            fPeakFunc->SetParName(gPeakNH(i),("na"+std::to_string(gPeakNH(i))).c_str());
        }
    }
}


// It is always advisable to fix any TF1 parameters which have no effect on the output function
// else minimisation errors may occur.
//
// Note that while twogaus can be turned off internally with bits (due to extra complexity),
// decay tails cannot be turned off with bits and are present when either peaks or steps are on.
// Decay tails can only be constrained in the TF1.

void Ultrapeak::FixUnusedParam(TF1* t){
    FixUnusedParam(t,N,cBits);
}

void Ultrapeak::FixUnusedParam(TF1* t,int bm,bool tg){
    TransientBitsClass<long> bits;
    bits.SetBit(kPeaks,1);
    bits.SetBit(kBack,!(cBackTypeN==bm));
    bits.SetBit(kStep,Step(bm));
    bits.SetBit(kPol0,Pol0(bm));
    bits.SetBit(kPol1,Pol1(bm));
    bits.SetBit(kPol2,Pol2(bm));
    bits.SetBit(k2Gaus,tg);
    bits.SetBit(kCentTrue,0);
    FixUnusedParam(t,NfromTF1(t),bits);
}

void Ultrapeak::FixUnusedParam(TF1* fPeakFunc,int n,TransientBitsClass<long>& bits){
    if(!bits.TestBit(kBack)){
        fPeakFunc->FixParameter(gUltraPol0,0);
    }
    if(bits.TestBit(kPol0)||!bits.TestBit(kBack)){
        fPeakFunc->FixParameter(gUltraPol1,0);
        fPeakFunc->FixParameter(gUltraOffsetOrPol2,0);
    }
    
    if(!bits.TestBit(kStep)){
        fPeakFunc->FixParameter(gUltraStep,0);
    }
	if(!bits.TestBit(k2Gaus)||!(bits.TestBit(kPeaks)||bits.TestBit(kStep))){
        fPeakFunc->FixParameter(gUltraTGWR,0.5);
        fPeakFunc->FixParameter(gUltraTGHR,0.5);
    }
    if(bits.TestBit(kDecOff)){
        fPeakFunc->FixParameter(gPeakSharing,1);
        fPeakFunc->FixParameter(gPeakDecay,1);
    }
    if(!(bits.TestBit(kPeaks)||bits.TestBit(kStep))){
        fPeakFunc->FixParameter(gPeakSharing,1);
        fPeakFunc->FixParameter(gPeakDecay,1);
        fPeakFunc->FixParameter(gPeakSigma,1);
        for(int i=0;i<n;i++){
            fPeakFunc->FixParameter(gPeakNH(i),0);
            fPeakFunc->FixParameter(gPeakNC(i),0);
        }
    }
}

// Check if fit parameters are too close to limits and constrain them if needed before further fitting
bool Ultrapeak::FitLimitations(TF1* fPeakFunc,const bool& Print){
	bool Changed=false;

    // If sharing is near 1, fix sharing and decay to avoid problems
    if(abs(fPeakFunc->GetParameter(gPeakSharing)-1)<0.01||TestBit(kDecOff)){
        if(!IsParFixed(fPeakFunc,gPeakSharing)){
			if(Print){cout<<"  Tail Disabled."<<endl;}
			fPeakFunc->FixParameter(gPeakSharing,1);
			Changed=true;
		}
        if(!IsParFixed(fPeakFunc,gPeakDecay)){
			fPeakFunc->FixParameter(gPeakDecay,1);
			Changed=true;
			// It is important any parameters not being used are fixed, else minimiser will have problems
		}
        SetBit(kDecOff);
    }
    
    // If sharing is near 0, fix sharing to avoid problems
    if(fPeakFunc->GetParameter(gPeakSharing)<0.01){ // If kDecOff, parameter was set to 1 above
        if(!IsParFixed(fPeakFunc,gPeakSharing)){
            if(Print){cout<<"  Tail Only."<<endl;}
            fPeakFunc->FixParameter(gPeakSharing,0);
			Changed=true;
        }
    }
    
    if(TestBit(k2Gaus)){
        // If twingaus share at limit OR decgaus dominant, disable twingaus
        if( fPeakFunc->GetParameter(gPeakSharing)<0.01 ||
            fPeakFunc->GetParameter(gUltraTGHR)<0.05  ||
            abs(fPeakFunc->GetParameter(gUltraTGHR)-1)<0.05 ||
            abs(fPeakFunc->GetParameter(gUltraTGWR)-1)<0.05){
            
            if(Print){cout<<"  Twin Gaus Disabled."<<endl;}
            
            if(!IsParFixed(fPeakFunc,gPeakSigma)){
                double ll,ul,LL,UL;
                fPeakFunc->GetParLimits(gPeakSigma,ll,ul);
                fPeakFunc->GetParLimits(gUltraTGWR,LL,UL);
                if(LL<1)ll*=LL;
                if(UL>1)ul*=UL;
                fPeakFunc->SetParameter(gPeakSigma,(ll+ul)*0.5);
                fPeakFunc->SetParLimits(gPeakSigma,ll,ul);
            }else{
				double s;
				AreaMeanSigma(s,fPeakFunc->GetParameters());
				fPeakFunc->FixParameter(gPeakSigma,s);
			}
            
            fPeakFunc->FixParameter(gUltraTGHR,0.5);
            fPeakFunc->FixParameter(gUltraTGWR,1);
            SetBit(k2Gaus,0);
			Changed=true;
        }
    }
    
    // If step is near 0, turn it off
    if(TestBit(kStep)&&fPeakFunc->GetParameter(gUltraStep)<1){
        if(Print){cout<<"  Step Disabled."<<endl;}
        fPeakFunc->FixParameter(gUltraStep,0);
        SetBit(kStep,0);
		Changed=true;
    }
    
    return Changed;
}


////////////////////////////////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////////////

void Ultrapeak::DrawPeak(FullFitHolder* fFit,TCanvas* pad,TH1* fHist){
	if(pad)pad->cd();

	double fLower,fUpper;
	fFit->GetRange(fLower,fUpper);
	double fPar[48];
	fFit->GetParameters(fPar);
	int N=NfromTF1(fFit);
	
	//This function is purely graphical AND heights are used within this function,
	//so rather than setting Ultrapeak bits we replace the parameters (using the bits)	
	double fParam[48];
	FixParameters(fPar,fParam,N,fFit->cBits);
	//Consequently we need to turn off any pesky ratio bits that were on.
	Ultrapeak fPeakFunc(N,fFit->cBits);
	for(int i=0;i<N;i++)fPeakFunc.SetBit(PBits(i),0);
	
	TF1 *fDraw = new TF1("fDraw",fPeakFunc,fLower,fUpper,fFit->GetNpar());fDraw->SetNpx(1000);
	fPeakFunc.SetBit(kPeaks,0);//Switch off the peaks for the background line
	TF1 *fBack = new TF1("fBack",fPeakFunc,fLower,fUpper,fFit->GetNpar());fBack->SetNpx(1000);
	
	fDraw->SetParameters(fParam);//Copy in those simplified parameters
	fBack->SetParameters(fParam);
	
	if(pad&&fHist)fHist->DrawCopy();
	
	fBack->SetLineColor(gStyle->GetLineColor());
	fBack->SetLineStyle(7);	
	if(pad)fBack->DrawCopy("same");
	if(fHist){
		TF1* ff=(TF1*)fBack->Clone();//NOT A TRUE CLONE, IS EMPTY OF COMPUTATION
		ff->AddToGlobalList(false);
		fHist->GetListOfFunctions()->Add(ff);
		ff->SetParent(fHist);
	}
	
	fDraw->SetLineColor(36);
// 	fDraw->SetLineColorAlpha(gStyle->GetLineColor(),0.5);
	fDraw->SetLineStyle(3);
	
	double fStepSum=0;
	for(int i=0;i<N;i++){
		fStepSum+=fParam[gPeakNH(i)];
		fDraw->SetParameter(gPeakNH(i),0);//turn off all peaks
	}
	fStepSum=fParam[gUltraStep]/fStepSum;
	
	if(N>1){
		for(int i=0;i<N;i++){
			fDraw->SetParameter(gPeakNH(i),fParam[gPeakNH(i)]);//turn one peak on
			if(fPeakFunc.TestBit(kStep))fDraw->SetParameter(gUltraStep,fParam[gPeakNH(i)]*fStepSum);//adjust background step
			if(pad)fDraw->DrawCopy("same");
			if(fHist){
				TF1* ff=(TF1*)fDraw->Clone();//NOT A TRUE CLONE, IS EMPTY OF COMPUTATION
				ff->AddToGlobalList(false);
				fHist->GetListOfFunctions()->Add(ff);
				ff->SetParent(fHist);
			}
			fDraw->SetParameter(gPeakNH(i),0);//turn it back off
		}
	}
	
	//Moved this to last (necessitating resetting line and params) so that it is last in function list of TH1
	fDraw->SetParameters(fParam);
	fDraw->SetLineColor(gStyle->GetFuncColor());
	fDraw->SetLineStyle(1);
	if(pad)fDraw->DrawCopy("same");
	if(fHist){
		TF1* ff=(TF1*)fDraw->Clone();//NOT A TRUE CLONE, IS EMPTY OF COMPUTATION
		ff->AddToGlobalList(false);
		fHist->GetListOfFunctions()->Add(ff);
		ff->SetParent(fHist);
	}
	delete fDraw;
	delete fBack;	
	
	gPad->Modified();
	gPad->Update();
}

// Calculated the peak error based on fit parameters
// If binwidth!=1 is provided the areas will be accordingly corrected
void Ultrapeak::MakeData(FullFitHolder* fHold,double binwidth){
    fHold->RedChiInflateErr=fHold->TestBit(kInflate);
    double SqrtRC=sqrt(fHold->InflateChi());
    // InflateChi returns 1 if the option to inflate is false
    
    //As this is the value in CVal, if it is not set, MakeData will be re-called later.
    fHold->CVal(VPIe(NfromTF1(fHold)-1),0);

	// Prepare by getting all the info
	double fLower,fUpper;
	fHold->GetRange(fLower,fUpper);
	int N=NfromTF1(fHold);//number of peaks
	fHold->CVal(VN,N);
	
	double fParam[48];
	fHold->GetParameters(fParam);

// 	string fName="Bkgd Grad";
// 	if(strcmp(fHold->GetParName(1), fName.c_str())==0)step=0;
	
	// Offset from decay peak tail contribution
	double sigD=fParam[gPeakSigma];
	if(fHold->TestBit(k2Gaus))AreaMeanSigma(sigD,fParam);
	fHold->CVal(VOff,TrueCentroid(0,sigD,fParam[gPeakDecay],fParam[gPeakSharing]));
    
	// Start calculating and adding things
	fHold->CVal(VChi,fHold->ReducedChi());
	
	for(int i=0;i<N;i++){
		
		// Centroid and Error
		UltrapeakCentroid fPeakCent(i,fHold->cBits);
		TF1 fCent("fCent",fPeakCent,-1,1,fHold->GetNpar());
		fCent.SetParameters(fParam);
		fHold->CVal(VPC(i),fCent.Eval(0));
		fHold->CVal(VPCe(i),SqrtRC*AnalyticalFullCovError(&fCent,fHold->GetCov()));
        // Now a full covariant centroid error
		
		// Full Area Count
		UltrapeakArea fPeakArea(i,fHold->cBits);
		TF1 fArea("fArea",fPeakArea,-1,1,fHold->GetNpar());
		fArea.SetParameters(fParam);
		double sA=fArea.Eval(0);
		double sE=SqrtRC*AnalyticalFullCovError(&fArea,fHold->GetCov());
        
        sA/=binwidth;
        sE/=binwidth;
		if(sE<sqrt(abs(sA)))sE=sqrt(abs(sA));
		fHold->CVal(VPA(i),sA);
		fHold->CVal(VPAe(i),sE);
	}
}

// Calculate areas based on fit function and integration
// Requires the histogram that was the target of the fit
void Ultrapeak::MakeData(FullFitHolder* fHold,TH1* hist,TH1* exclusion){
    fHold->RedChiInflateErr=fHold->TestBit(kInflate);
    double RC=fHold->InflateChi();
    // InflateChi returns 1 if the option to inflate is false

	//Calculate the area from the peak function
	MakeData(fHold,hist->GetXaxis()->GetBinWidth(1));
	
	//Calculate the area from the histogram integral
	
	double fParam[48];
	fHold->GetParameters(fParam);
	int N=NfromTF1(fHold);//number of peaks	
    
    vector<int> upbin;
    vector<int> downbin;
    vector<vector<int>> ipeak;
    vector<bool> used(N,true);
    
    double sig3=fParam[gPeakSigma]*3;
    if(fHold->TestBit(k2Gaus))sig3*=fParam[gUltraTGWR];
    double tail=3.9*(1-fParam[gPeakSharing])*fParam[gPeakDecay];
    tail+=sig3;
    
    //Find the bin discrete integration limits
	for(int i=0;i<N;i++){
        upbin.push_back(hist->FindBin(fHold->CVal(VPC(i))+sig3));
        downbin.push_back(hist->FindBin(fHold->CVal(VPC(i))-tail));
        ipeak.push_back(vector<int>(1,i));        
    }
    
    int groupsN=N;
    
    //Check for overlap in integration area
	for(int i=N-1;i>=0;i--){
        for(int j=i-1;j>=0;j--){            
            if((upbin[i]>=downbin[j]&&upbin[i]<=upbin[j])||
            (upbin[j]>=downbin[i]&&upbin[j]<=upbin[i])){
                if(upbin[j]<upbin[i])upbin[j]=upbin[i];
                if(downbin[j]>downbin[i])downbin[j]=downbin[i];
                for(unsigned int s=0;s<ipeak[i].size();s++){
                    ipeak[j].push_back(ipeak[i][s]);
                }
                
                used[i]=false;
                groupsN--;
                j=-1;
                break;
            }
        }
    }
    
//  cout<<endl<<endl<<"groupsN "<<groupsN;
        
	for(int i=0;i<N;i++){
        if(!used[i])continue;
        
        // If exclusion ranges were used in the fit, check if any of the ranges interfere
        if(exclusion){
            bool goodrange=true;
            for(int b=downbin[i];b<=upbin[i];b++){
                if(exclusion->GetBinContent(b)==0&&hist->GetBinContent(b)!=0){
                    goodrange=false;
                    break;
                }
            }
            if(!goodrange)continue;
        }
        
        // Calculate full integrals and error of the histogram
        double IntErr=0;
        double fTotal=hist->IntegralAndError(downbin[i],upbin[i],IntErr);
        
        // Prepare our background functions
        double fLower=hist->GetXaxis()->GetBinLowEdge(downbin[i]);
        double fUpper=hist->GetXaxis()->GetBinUpEdge(upbin[i]);
        Ultrapeak fPeakFunc(N,fHold->cBits);
        fPeakFunc.SetBit(kPeaks,0);
        TF1 fBack("fBack",fPeakFunc,fLower,fUpper,fHold->GetNpar());
        fBack.SetParameters(fParam);
        
        // Calculate integral of the background function
        double bWidth=hist->GetXaxis()->GetBinWidth(1);
        double fBackInt=fBack.Integral(fLower,fUpper)/bWidth;
    
        // Calculate very coarse background fn error
        double fBackIntErrSq=0;
        for(int b=downbin[i];b<=upbin[i];b++){
            double bErr=AnalyticalFullCovError(&fBack,fHold->GetCov(),hist->GetXaxis()->GetBinCenter(b))*bWidth;
            fBackIntErrSq+=bErr*bErr;
        }
        fBackIntErrSq*=RC;
      
        if(fBackInt>fBackIntErrSq)fBackIntErrSq=fBackInt;
        
        // Start calculating and adding things
        double peakcounts=fTotal-fBackInt;
        double peakcerror=sqrt(IntErr*IntErr+fBackIntErrSq);
        
        // If this integration region contains multiple peaks,
        // The area integral area is split based on their relative size in the fit/
        // The fit error on their relative fraction is caluclated and included.
        if(ipeak[i].size()>1){
            UltrapeakFrac fPeakFrac(ipeak[i],N,0,fHold->cBits);
            for(unsigned int s=0;s<ipeak[i].size();s++){
                int Ni=ipeak[i][s];
                fPeakFrac.N_i=Ni;
                TF1 fFrac("fFrac",fPeakFrac,-1,1,fHold->GetNpar());
                fFrac.SetParameters(fParam);
                double pF=fFrac.Eval(0);
                double pFE=AnalyticalFullCovError(&fFrac,fHold->GetCov());
                
          		double peak=peakcounts*pF;
                double peakerror=pow(pFE/pF,2)+pow(peakcerror/peakcounts,2);	
                peakerror=sqrt(peakerror)*peak;
                //peakerror=sqrt(peakerror*RC)*peak;// As peakcerror already include a RedChi inflation decided not to do another here as that appeared to be double inflating. The cowboy RedChi inflation going on around here is already a bit much
                
                fHold->CVal(VPI(Ni),peak);
                fHold->CVal(VPIe(Ni),peakerror);      
            }  
        }else{
            fHold->CVal(VPI(i),peakcounts);
            fHold->CVal(VPIe(i),peakcerror);   
        }
    }
}

void Ultrapeak::PrintTitles(ostream& ofs){
	ofs<<endl<<setw(10)<<"Red.Chi."<<setw(11)<<"X_max."<<setw(11)<<"Cent."<<setw(11)<<"[error]";
	ofs<<setw(11)<<"Area."<<setw(11)<<"[error]";
	ofs<<setw(11)<<"Int."<<setw(11)<<"[error]"<<flush;
}       

pair<double,double> Ultrapeak::CalculateWidths(FullFitHolder* fHold){
	double p[48]={0};
	fHold->GetParameters(p);
	const double sigma=p[gPeakSigma];
	if(!(sigma>0))return make_pair(0.0,0.0);
	p[gPeakNH(0)]=1;
	p[gPeakNC(0)]=0;
	Ultrapeak profile(1,true,cBackTypeN,fHold->TestBit(k2Gaus),false);
	profile.SetBit(kDecOff,fHold->TestBit(kDecOff));
	double x0[1]={0};
	double ymax=profile(x0,p);
	double xmax=0;
	for(int direction : {-1,1}){
		double previous=profile(x0,p);
		for(int step=1;step<=100000;step++){
			x0[1]={direction*step*0.01*sigma};
			const double y=profile(x0,p);
			if(y>ymax){ymax=y;xmax=x0[0];}
			if(y<previous)break;
			previous=y;
		}
	}
	p[gPeakNC(0)]=p[gPeakNC(0)]-xmax;

	if(!(ymax>0))return make_pair(0.0,0.0);
	auto width=[&](double fraction){
		double total=0;
		for(int direction : {-1,1}){
			double inner=0, outer=0;
			bool found=false;
			for(int step=1;step<=100000;step++){
				outer=direction*step*0.1*sigma;
				double x[1]={outer};
				const double y=profile(x,p);
				if(y<=fraction*ymax){found=true;break;}
				inner=outer;
			}
			if(!found)return 0.0;
			for(int step=1;step<=10;step++){
				double x[1]={inner+direction*step*0.01*sigma};
				const double y=profile(x,p);
				if(y<=fraction*ymax){outer=x[0];break;}
			}
			total+=abs(outer);
		}
		return total;
	};
	return make_pair(width(0.5),width(0.1));
}

void Ultrapeak::PrintData(FullFitHolder* fHold,bool titles,TH1* hist,ostream& ofs){
	if(fHold->CValS()<VPIe(NfromTF1(fHold)-1))MakeData(fHold,hist);
	PrintData(fHold,titles,hist->GetXaxis()->GetBinWidth(1),ofs);
}
void Ultrapeak::PrintData(FullFitHolder* fHold,bool titles,double binwidth,ostream& ofs){
	
	if(gGlobalUltrapeakPrintWidths){
		pair<double,double> widths=CalculateWidths(fHold);
		streamsize oldPrecision=ofs.precision();
		ofs<<endl<<setprecision(3)<<"  FWHM: "<<widths.first<<"  FWTM: "<<widths.second<<endl;
		ofs.precision(oldPrecision);
	}

	int N=NfromTF1(fHold);//number of peaks
	if(titles) PrintTitles();
		
	if(fHold->CValS()<VPAe(N-1))MakeData(fHold,binwidth);

	for(int i=0;i<N;i++){
		//New error check
		double delta_A=fHold->CVal(VPA(i))-fHold->CVal(VPI(i));
		double sumerr=fHold->CVal(VPAe(i))+fHold->CVal(VPIe(i));
		bool fiterr=(abs(delta_A)>sumerr);
		
		ofs<<endl<<setw(10)<<fHold->CVal(VChi)<<" ";//chi
        if(fHold->TestBit(kCentTrue)){
            ofs<<setw(10)<<" -"<<" "<<setw(10)<<fHold->CVal(VPC(i))<<" ";
        }else{
            ofs<<setw(10)<<fHold->CVal(VPC(i))<<" ";
            ofs<<setw(10)<<fHold->CVal(VPC(i))+fHold->CVal(VOff)<<" ";
        }
        ofs<<setw(10)<<fHold->CVal(VPCe(i))<<" ";
		ofs<<setw(10)<<fHold->CVal(VPA(i))<<" "<<setw(10)<<fHold->CVal(VPAe(i))<<" ";
		if(fHold->CVal(VPI(i))>0){
			ofs<<setw(10)<<fHold->CVal(VPI(i))<<" "<<setw(10)<<fHold->CVal(VPIe(i))<<flush;
			if(fiterr)ofs<<" Err."<<flush;
		}else{
			ofs<<setw(10)<<" -"<<" "<<setw(10)<<" -"<<flush;
		}
	}	
}



Double_t _fx1[348] = {-4,-3.984,-3.968,-3.952,-3.936,-3.92,-3.904,-3.888,-3.872,-3.856,-3.84,-3.824,-3.808,-3.792,-3.776,-3.76,-3.744,-3.728,
-3.712,-3.696,-3.68,-3.664,-3.648,-3.632,-3.616,-3.6,-3.584,-3.568,-3.552,-3.536,-3.52,-3.504,-3.488,-3.472,-3.456,-3.44,-3.424,-3.408,-3.392,
-3.376,-3.36,-3.344,-3.328,-3.312,-3.296,-3.28,-3.264,-3.248,-3.232,-3.216,-3.2,-3.184,-3.168,-3.152,-3.136,-3.12,-3.104,-3.088,-3.072,-3.056,
-3.04,-3.024,-3.008,-2.992,-2.976,-2.96,-2.944,-2.928,-2.912,-2.896,-2.88,-2.864,-2.848,-2.832,-2.816,-2.8,-2.784,-2.768,-2.752,-2.736,-2.72,
-2.704,-2.688,-2.672,-2.656,-2.64,-2.624,-2.608,-2.592,-2.576,-2.56,-2.544,-2.528,-2.512,-2.496,-2.48,-2.464,-2.448,-2.432,-2.416,-2.4,-2.384,
-2.368,-2.352,-2.336,-2.32,-2.304,-2.288,-2.272,-2.256,-2.24,-2.224,-2.208,-2.192,-2.176,-2.16,-2.144,-2.128,-2.112,-2.096,-2.08,-2.064,-2.048,
-2.032,-2.016,-2,-1.984,-1.968,-1.952,-1.936,-1.92,-1.904,-1.888,-1.872,-1.856,-1.84,-1.824,-1.808,-1.792,-1.776,-1.76,-1.744,-1.728,-1.712,
-1.696,-1.68,-1.664,-1.648,-1.632,-1.616,-1.6,-1.584,-1.568,-1.552,-1.536,-1.52,-1.504,-1.488,-1.472,-1.456,-1.44,-1.424,-1.408,-1.392,-1.376,
-1.36,-1.344,-1.328,-1.312,-1.296,-1.28,-1.264,-1.248,-1.232,-1.216,-1.2,-1.184,-1.168,-1.152,-1.136,-1.12,-1.104,-1.088,-1.072,-1.056,-1.04,
-1.024,-1.008,-0.992,-0.976,-0.96,-0.944,-0.928,-0.912,-0.896,-0.88,-0.864,-0.848,-0.832,-0.816,-0.8,-0.784,-0.768,-0.752,-0.736,-0.72,-0.704,
-0.688,-0.672,-0.656,-0.64,-0.624,-0.608,-0.592,-0.576,-0.56,-0.544,-0.528,-0.512,-0.496,-0.48,-0.464,-0.448,-0.432,-0.416,-0.4,-0.384,-0.368,
-0.352,-0.336,-0.32,-0.304,-0.288,-0.272,-0.256,-0.24,-0.224,-0.208,-0.192,-0.176,-0.16,-0.144,-0.128,-0.112,-0.096,-0.08,-0.064,-0.048,-0.032,
-0.016,0,0.016,0.032,0.048,0.064,0.08,0.096,0.112,0.128,0.144,0.16,0.176,0.192,0.208,0.224,0.24,0.256,0.272,0.288,0.304,0.32,0.336,0.352,0.368,
0.384,0.4,0.416,0.432,0.448,0.464,0.48,0.496,0.512,0.528,0.544,0.56,0.576,0.592,0.608,0.624,0.64,0.656,0.672,0.688,0.704,0.72,0.736,0.752,0.768,
0.784,0.8,0.816,0.832,0.848,0.864,0.88,0.896,0.912,0.928,0.944,0.96,0.976,0.992,1.008,1.024,1.04,1.056,1.072,1.088,1.104,1.12,1.136,1.152,1.168,
1.184,1.2,1.216,1.232,1.248,1.264,1.28,1.296,1.312,1.328,1.344,1.36,1.376,1.392,1.408,1.424,1.44,1.456,1.472,1.488,1.504,1.52,1.536,1.552};
Double_t _fy1[348] = {-40.7231,-40.6326,-40.5418,-40.4509,-40.3598,-40.2684,-40.1769,-40.0851,-39.9931,-39.901,-39.8086,-39.716,-39.6232,
-39.5301,-39.4369,-39.3434,-39.2497,-39.1558,-39.0617,-38.9673,-38.8728,-38.7779,-38.6829,-38.5876,-38.4921,-38.3964,-38.3004,-38.2042,-38.1077,
-38.0111,-37.9141,-37.8169,-37.7195,-37.6218,-37.5239,-37.4257,-37.3273,-37.2286,-37.1297,-37.0305,-36.931,-36.8313,-36.7313,-36.631,-36.5305,
-36.4297,-36.3286,-36.2273,-36.1256,-36.0237,-35.9215,-35.8191,-35.7163,-35.6133,-35.5099,-35.4063,-35.3024,-35.1982,-35.0936,-34.9888,-34.8837,
-34.7783,-34.6725,-34.5665,-34.4601,-34.3534,-34.2464,-34.1391,-34.0315,-33.9235,-33.8152,-33.7066,-33.5976,-33.4883,-33.3787,-33.2687,-33.1584,
-33.0477,-32.9367,-32.8253,-32.7135,-32.6014,-32.489,-32.3762,-32.263,-32.1494,-32.0355,-31.9212,-31.8065,-31.6914,-31.5759,-31.4601,-31.3438,
-31.2272,-31.1101,-30.9927,-30.8748,-30.7565,-30.6379,-30.5188,-30.3993,-30.2793,-30.159,-30.0382,-29.9169,-29.7953,-29.6732,-29.5506,-29.4276,
-29.3042,-29.1803,-29.0559,-28.9311,-28.8058,-28.68,-28.5538,-28.4271,-28.2999,-28.1722,-28.044,-27.9153,-27.7862,-27.6565,-27.5264,-27.3957,
-27.2645,-27.1328,-27.0006,-26.8678,-26.7346,-26.6008,-26.4664,-26.3316,-26.1961,-26.0602,-25.9237,-25.7866,-25.649,-25.5108,-25.372,-25.2327,
-25.0928,-24.9524,-24.8113,-24.6697,-24.5275,-24.3847,-24.2413,-24.0973,-23.9527,-23.8075,-23.6617,-23.5153,-23.3683,-23.2207,-23.0724,-22.9236,
-22.7741,-22.624,-22.4732,-22.3219,-22.1699,-22.0173,-21.864,-21.7102,-21.5556,-21.4005,-21.2447,-21.0883,-20.9312,-20.7735,-20.6152,-20.4562,
-20.2966,-20.1364,-19.9755,-19.814,-19.6519,-19.4891,-19.3257,-19.1617,-18.9971,-18.8319,-18.666,-18.4995,-18.3325,-18.1648,-17.9966,-17.8277,
-17.6583,-17.4883,-17.3178,-17.1467,-16.975,-16.8028,-16.6301,-16.4569,-16.2832,-16.109,-15.9343,-15.7591,-15.5835,-15.4075,-15.231,-15.0541,
-14.8769,-14.6992,-14.5213,-14.343,-14.1644,-13.9855,-13.8063,-13.6269,-13.4473,-13.2675,-13.0875,-12.9075,-12.7273,-12.547,-12.3667,-12.1863,
-12.006,-11.8258,-11.6456,-11.4656,-11.2857,-11.106,-10.9266,-10.7475,-10.5687,-10.3902,-10.2122,-10.0346,-9.8575,-9.681,-9.5051,-9.3298,-9.1553,
-8.9815,-8.8085,-8.6363,-8.4651,-8.2948,-8.1255,-7.9573,-7.7902,-7.6243,-7.4597,-7.2963,-7.1343,-6.9737,-6.8146,-6.657,-6.5009,-6.3465,-6.1938,
-6.0428,-5.8935,-5.7461,-5.6006,-5.457,-5.3154,-5.1758,-5.0383,-4.9029,-4.7696,-4.6385,-4.5096,-4.3829,-4.2586,-4.1365,-4.0167,-3.8993,-3.7842,
-3.6715,-3.5611,-3.4532,-3.3476,-3.2445,-3.1437,-3.0453,-2.9493,-2.8557,-2.7644,-2.6755,-2.5889,-2.5046,-2.4225,-2.3427,-2.2651,-2.1898,-2.1165,
-2.0454,-1.9764,-1.9094,-1.8445,-1.7815,-1.7205,-1.6613,-1.6041,-1.5486,-1.4949,-1.4429,-1.3926,-1.3439,-1.2968,-1.2513,-1.2073,-1.1648,-1.1237,
-1.0839,-1.0456,-1.0085,-0.9727,-0.9381,-0.9047,-0.8725,-0.8414,-0.8113,-0.7823,-0.7544,-0.7274,-0.7013,-0.6762,-0.6519,-0.6285,-0.606,-0.5842,
-0.5632,-0.543,-0.5234,-0.5046,-0.4864,-0.4689,-0.452,-0.4357,-0.42,-0.4049,-0.3903,-0.3762,-0.3627,-0.3496,-0.337,-0.3248,-0.3131,-0.3018,-0.2909,-0.2804};

TGraph Ultrapeak::DecayXR10(348,_fx1,_fy1);

double DecGausMaxX(const double& sig,const double& dec){
  return Ultrapeak::DecayXR10.Eval(log10(sig/dec))*(sig/10.);
}

Double_t _fx2[57] = {1000,31.6228,25.1189,19.9526,15.8489,12.5893,10,7.94328,6.30957,5.01187,3.98107,3.16228,2.51189,1.99526,1.58489,1.25893,1,
    0.794328,0.630957,0.501187,0.398107,0.316228,0.251189,0.199526,0.158489,0.125893,0.1,0.0794328,0.0630957,0.0501187,0.0398107,0.0316228,0.0251189,
    0.0199526,0.0158489,0.0125893,0.01,0.00794328,0.00630957,0.00501187,0.00398107,0.00316228,0.00251189,0.00199526,0.00158489,0.00125893,0.001,
    0.000794328,0.000630957,0.000501187,0.000398107,0.000316228,0.000251189,0.000199526,0.000158489,0.000125893,0.0001};
Double_t _fy2[57] = {1,1.00158,1.00082,1.00251,1.00315,1.00397,1.00625,1.00964,1.01532,1.02443,1.03599,1.0506,1.07243,1.10047,1.13668,1.18408,
    1.232,1.29346,1.36499,1.45029,1.53249,1.63469,1.74948,1.87906,2.0082,2.14937,2.32267,2.49094,2.67437,2.87639,3.06685,3.27634,3.47623,3.70301,
    3.92846,4.121,4.323,4.48111,4.63748,4.84231,5.01179,5.21374,5.38461,5.5228,5.68368,5.82371,5.949,6.05754,6.1803,6.32168,6.43679,6.63297,6.81713,
    6.94421,7.12563,7.26071,7.40667};

TGraph Ultrapeak::DecayCorrPow(57,_fx2,_fy2);

double DecMaxCorrPow(const double& sig,const double& dec){
  return Ultrapeak::DecayCorrPow.Eval(sig/dec);
}
