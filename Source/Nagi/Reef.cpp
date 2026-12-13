#include "Reef.h"
#include "Engine/World.h"
#include "Modules/ModuleManager.h"
#include "Components/SceneComponent.h"
#include "Components/LightComponent.h"
#include "UObject/UObjectGlobals.h"
#include "Engine/StaticMesh.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "Engine/DirectionalLight.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl,Nagi,"Nagi");
using V=FVector;
using I=UInstancedStaticMeshComponent;
AReefMode::AReefMode(){ DefaultPawnClass=ADiver::StaticClass(); }
ADiver::ADiver(){
 PrimaryActorTick.bCanEverTick=true;
 SetRootComponent(CreateDefaultSubobject<USceneComponent>("Root"));
 auto Cam=CreateDefaultSubobject<UCameraComponent>("Eyes");
 Cam->SetupAttachment(RootComponent);
 Cam->FieldOfView=94;
 Sound=CreateDefaultSubobject<UAudioComponent>("Water");
 Sound->SetupAttachment(RootComponent);
 Sound->bAutoActivate=false;
}
static FTransform Shape(V P,V S,FRotator R=FRotator::ZeroRotator){
 return FTransform(R,P,S/100.);
}
void ADiver::BeginPlay(){
 Super::BeginPlay();
 SetActorLocation(V(-2100,0,155));
 auto W=GetWorld();
 auto Stage=W->SpawnActor<AActor>();
 auto Base=NewObject<USceneComponent>(Stage);
 Stage->SetRootComponent(Base);
 Base->RegisterComponent();
 auto Ball=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
 auto Box=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 auto Palette=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Nagi/M_ReefTint.M_ReefTint"));
 const FName TintKey(Palette?TEXT("ReefTint"):TEXT("Color"));
 if(!Palette){
  UE_LOG(LogTemp,Warning,TEXT("Nagi: M_ReefTint missing, using BasicShapeMaterial"));
  Palette=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
 }
 auto Batch=[&](const TCHAR* Hex,bool Cube=false){
  auto C=NewObject<I>(Stage);
  C->SetupAttachment(Base);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  C->SetStaticMesh(Cube?Box:Ball);
  auto Mat=C->CreateDynamicMaterialInstance(0,Palette);
  if(Mat) Mat->SetVectorParameterValue(TintKey,FLinearColor::FromSRGBColor(FColor::FromHex(Hex)));
  C->RegisterComponent();
  return C;
 };
 auto Sun=W->SpawnActor<ADirectionalLight>();
 Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
 Sun->SetActorRotation(FRotator(-62,34,0));
 Sun->GetLightComponent()->SetIntensity(3.35f);
 auto Surface=[](I* Mesh,const TCHAR* Path){
  if(auto Material=LoadObject<UMaterialInterface>(nullptr,Path)){
   Mesh->SetMaterial(0,Material);
   return true;
  }
  return false;
 };
 auto Fog=W->SpawnActor<AExponentialHeightFog>()->GetComponent();
 Fog->SetMobility(EComponentMobility::Movable);
 Fog->SetFogDensity(.29f);
 Fog->SetStartDistance(280.f);
 Fog->SetFogHeightFalloff(.001f);
 Fog->FogInscatteringLuminance=FLinearColor(.009,.21,.38);
 Fog->MarkRenderStateDirty();
 auto Bed=Batch(TEXT("D6C59D"),true);
 Surface(Bed,TEXT("/Game/Nagi/M_Sand03.M_Sand03"));
 Bed->AddInstance(Shape(V(0,0,-50),V(14000,14000,100)));
 auto Roof=Batch(TEXT("59DFE6"),true);
 Surface(Roof,TEXT("/Game/Nagi/M_Water03.M_Water03"));
 Roof->SetCastShadow(false);
 Roof->AddInstance(Shape(V(0,0,865),V(14000,14000,50)));
 Glints=Batch(TEXT("C8FFFF"));
 Glints->SetCastShadow(false);
 FRandomStream Rand(398);
 auto R=[&](float a,float b){return Rand.FRandRange(a,b);};
 auto Stone=Batch(TEXT("38727A"));
 Surface(Stone,TEXT("/Game/Nagi/M_Rock03.M_Rock03"));
 FRandomStream Detail(275);
 auto DRange=[&](float a,float b){return Detail.FRandRange(a,b);};
 auto Beams=Batch(TEXT("BFFBFF"));
 Beams->SetCastShadow(false);
 if(Surface(Beams,TEXT("/Game/Nagi/M_Rays03.M_Rays03"))){
  const V Axis(.44,.297,-1);
  for(int m=0;m<22;m++){
   V Origin(-3100+m*287,DRange(-890,550),840);
   if(m==7) Origin=V(-1100,-210,840);
   for(int k=0;k<4;k++){
    const double Width=DRange(38,173);
    Beams->AddInstance(Shape(Origin+Axis*420+V(DRange(-120,120),k*61,0),
     V(1020,Width,Width),Axis.Rotation()));
   }
  }
 }
 for(int m=0;m<6;m++){
  auto Flecks=Batch(m%2?TEXT("C9FFFF"):TEXT("FFEFCC"));
  Flecks->SetCastShadow(false);
  Plankton.Add(Flecks);
  for(int k=0;k<280;k++){
   double Size=DRange(.44,1.85);
   Flecks->AddInstance(Shape(V(DRange(-3200,3200),DRange(-1900,1900),DRange(56,780)),V(Size,Size,Size)));
  }
 }
 auto Sand=Batch(TEXT("DFC89D"));
 I* Reef[]={Batch(TEXT("FF576E")),Batch(TEXT("FFA539")),Batch(TEXT("BD78FF")),Batch(TEXT("F63997")),Batch(TEXT("36D9AC"))};
 for(int j=0;j<500;j++){
  Glints->AddInstance(Shape(V(R(-3500,3500),R(-2400,2400),835),V(R(70,320),R(6,38),12),FRotator(0,R(-25,25),0)));
  Sand->AddInstance(Shape(V(R(-3100,3100),R(-1900,1900),0),V(R(8,55),R(6,24),R(3,10))));
 }
 for(int j=0;j<144;j++){
  double x=R(-3300,3300),y=(j%2?1:-1)*R(440,2150)+135*sin(x*.003);
  double r=R(80,210);
  // Two staggered rows along the sand channel.
  if(j>=96){
   x=-2875+250*((j-96)/2)+R(-42,42);
   y=(j%2?1:-1)*R(300,370)+60*sin(x*.004);
   r=R(94,144);
  }
  Rocks.Add(V(x,y,r));
  Stone->AddInstance(Shape(V(x,y,0),V(2*r,2*r,1.7*r)));
  // Overlapping weathered ledges keep the central rock as the collision core.
  for(int t=0;t<7;t++){
   double Angle=t*.898+DRange(-.18,.18);
   V Out(cos(Angle),sin(Angle),0);
   double Scale=r*DRange(.51,1.);
   Stone->AddInstance(Shape(V(x,y,r*DRange(.07,.47))+Out*(.59*r),
    V(Scale,1.31*Scale,.69*Scale),FRotator(DRange(-24,24),Angle*57.296,DRange(-15,15))));
  }
  I* Coral=Reef[j%5];
  for(int k=0;k<9;k++){
   V P(x+R(-.45,.45)*r,y+R(-.45,.45)*r,.72*r);
   if(j%4==1){
    // Rounded finger coral with contrasting tips.
    double H=R(52,110);
    Coral->AddInstance(Shape(P+V(0,0,H*.38),V(27,27,H)));
    Reef[(j+1)%5]->AddInstance(Shape(P+V(0,0,H*.82),V(21,21,18)));
    continue;
   }
   if(j%4==2){
    // A fan spreading across a single inclined plane.
    double f=(k-4)*.25;
    P=V(x,y,.78*r);
    V Stem(f*79,f*33,137-62*f*f);
    Coral->AddInstance(Shape(P+Stem*.5,V(Stem.Size()+13,13,13),Stem.Rotation()));
    for(int b=0;b<3;b++){
     V Twig(21*f,9*f,31);
     Coral->AddInstance(Shape(P+Stem*(.53+.22*b)+Twig*.5,V(Twig.Size()+8,9,9),Twig.Rotation()));
    }
    continue;
   }
   if(j%4==0){
    Coral->AddInstance(Shape(P+V(0,0,k*8),V(115-k*6,85-k*4,17),FRotator(R(-12,12),0,0)));
    continue;
   }
   V D(R(-42,42),R(-42,42),R(64,115));
   auto Branch=[&](V A,V B,double Width){
    Coral->AddInstance(Shape(A+B*.5,V(B.Size()+Width,Width,Width),B.Rotation()));
   };
   Branch(P,D,21);
   for(int b=0;b<3;b++) Branch(P+D*(.55+.2*b),V(R(-33,33),R(-33,33),R(23,47)),13);
  }
 }
 for(auto Hex:{TEXT("FF7907"),TEXT("FFE02A"),TEXT("275BFA")}){
  TArray<I*> Parts={Batch(Hex),Batch(TEXT("FFF6DC")),Batch(TEXT("FFBD11")),Batch(TEXT("071832"))};
  for(auto C:Parts) for(int n=0;n<18;n++) C->AddInstance(FTransform::Identity);
  Schools.Add(Parts);
  for(int n=0;n<18;n++){
   FishPos.Add(V::ZeroVector);
   FishVel.Add(V::ZeroVector);
   EscapeTime.Add(0.f);
   TailPhase.Add(float(n));
  }
 }
 Sea=NewObject<USoundWaveProcedural>(this);
 Sea->SetSampleRate(24000);
 Sea->NumChannels=1;
 Sea->Duration=INDEFINITELY_LOOPING_DURATION;
 FillAudio();
 Sound->SetSound(Sea.Get());
 Sound->Play();
}
void ADiver::FillAudio(){
 while(Sea->GetAvailableAudioByteCount()<12000){
  int16 Data[1200];
  for(auto& Value:Data){
   double t=Sample++/24000.,u=fmod(t,2.37),v=fmod(t,4);
   Noise+=.032f*(FMath::FRandRange(-1.f,1.f)-Noise);
   double wave=Noise*(.68+.2*sin(t*.75)+Flow*.7);
   double bubble=.046*sin(6.283185*u*(490+580*u))*exp(-17*u);
   double note=110*(1+((Sample/96000)%3)*.25);
   double pad=.018*(sin(6.283185*t*note)+sin(9.424778*t*note)) * sin(v*.785398);
   Value=int16(28000*FMath::Clamp(wave+bubble+pad,-1.,1.));
  }
  Sea->QueueAudio(reinterpret_cast<uint8*>(Data),sizeof(Data));
 }
}
void ADiver::Tick(float Dt){
 Super::Tick(Dt);
 auto PC=Cast<APlayerController>(GetController());
 if(!PC || !Sea)return;
 Time+=Dt;
 auto Key=[&](FKey K){return int(PC->IsInputKeyDown(K));};
 float dx,dy;
 PC->GetInputMouseDelta(dx,dy);
 Yaw+=dx*.13f+85*Dt*(Key(EKeys::Right)-Key(EKeys::Left));
 Pitch=FMath::Clamp(Pitch+dy*.13f+75*Dt*(Key(EKeys::Up)-Key(EKeys::Down)),-84.f,84.f);
 V P=GetActorLocation();
 if(Key(EKeys::R)){ P=V(-2100,0,155);Yaw=0;Pitch=7;Swim=false; }
 if(PC->WasInputKeyJustPressed(EKeys::M)){Muted=!Muted;Sound->SetVolumeMultiplier(Muted?0.f:1.f);}
 int z=Key(EKeys::SpaceBar)-Key(EKeys::LeftControl)-Key(EKeys::C);
 if(z>0)Swim=true;
 V Move=FRotator(Swim?Pitch:0,Yaw,0).Vector()*(Key(EKeys::W)-Key(EKeys::S))
 +FRotator(0,Yaw+90,0).Vector()*(Key(EKeys::D)-Key(EKeys::A))+V(0,0,z);
 Flow=FMath::FInterpTo(Flow,Move.IsNearlyZero()?0.f:1.f,Dt,4.f);
 Phase+=Dt*Flow*8;
 P+=Move.GetClampedToMaxSize(1)*Dt*(Key(EKeys::LeftShift)?460:Swim?290:185);
 if(P.Z<=155){Swim=false;P.Z=155;}
 P.Z=FMath::Min(P.Z,775.);
 for(V B:Rocks){
  V D(P.X-B.X,P.Y-B.Y,0);
  if(P.Z<B.Z*.85+161 && D.Size()<B.Z+50) P+=D.GetSafeNormal()*(B.Z+50-D.Size());
 }
 P.X=FMath::Clamp(P.X,-2900.,2900.);
 P.Y=FMath::Clamp(P.Y,-1700.,1700.);
 SetActorLocationAndRotation(P,FRotator(Pitch,Yaw,Swim?0:Flow*sin(Phase)*.5));
 FillAudio();
 for(int m=0;m<Plankton.Num();m++){
  const double A=Time*(.22+.024*m)+m*2.4;
  Plankton[m]->SetRelativeLocation(V(69*sin(A),43*cos(A*1.31),39*sin(A*1.54)));
 }
 Glints->SetRelativeLocation(V(60*sin(Time*.6),32*cos(Time),2*sin(Time)));
 for(int s=0;s<3;s++){
  auto& Parts=Schools[s];
  for(int n=0;n<18;n++){
   double a=Time*(.15+s*.025)+s*2+n*.34;
   V Q(2060*cos(a),145*sin(a)+115*sin(3*a+n),200+s*98+49*sin(Time+n));
   const int Id=s*18+n;
   V& F=FishPos[Id];
   V& Velocity=FishVel[Id];
   float& Alarm=EscapeTime[Id];
   V Cruise=V(-2060*sin(a),145*cos(a)+345*cos(3*a+n),0)*(.15+s*.025);
   if(F.IsZero()){F=Q;Velocity=Cruise;}
   const double Step=FMath::Min(double(Dt),.08);
   V Away=F-P;
   double Range=Away.Size();
   if(Range<285) Alarm=.65f;
   else Alarm=FMath::Max(0.f,Alarm-Dt);
   const bool Flee=Alarm>0;
   V Goal=(Cruise+(Q-F)*1.45).GetClampedToMaxSize(405);
   if(Flee){
    V Scatter(0,(Id%2?1:-1)*.39,.24+.13*sin(Id));
    Goal=(Away.GetSafeNormal()+Scatter).GetSafeNormal()*(510+22*(Id%5));
   }
   // Rise over reef shelves, including during a burst.
   for(const V& Rock:Rocks){
    V Ahead=F+Goal*.18-Rock;
    if(Ahead.SizeSquared2D()<FMath::Square(Rock.Z+34.) && F.Z<.85*Rock.Z+155)
     Goal.Z=FMath::Max(Goal.Z,395.);
   }
   Velocity+=(Goal-Velocity)*(1.-exp(-Step*(Flee?12.:4.)));
   F+=Velocity*Step;
   F.Z=FMath::Clamp(F.Z,85.,755.);
   F.X=FMath::Clamp(F.X,-3460.,3460.);
   F.Y=FMath::Clamp(F.Y,-2300.,2300.);
   Q=F;
   FRotator Rot=Velocity.Rotation();
   TailPhase[Id]+=Dt*(Flee?23.f:10.f);
   auto Part=[&](int i,V Offset,V Size,double Swing=0){
    Parts[i]->UpdateInstanceTransform(n,Shape(Q+Rot.RotateVector(Offset),Size,Rot+FRotator(0,Swing,0)),false,n==17);
   };
   Part(0,V::ZeroVector,V(44,14,23));
   Part(1,V(6,0,0),V(6,14.6,23));
   Part(2,V(-23,3*sin(TailPhase[Id]),0),V(14,4,20),24*sin(TailPhase[Id]));
   Part(3,V(13,0,3),V(4,13,4));
  }
 }
}
