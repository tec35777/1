#include "Reef.h"
#include "ProceduralMeshComponent.h"
#include "EngineUtils.h"
#include "Engine/StaticMeshActor.h"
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
static double Channel(double X){
 return 82*sin(X*.0026)+37*sin(X*.0051);
}
static double Seabed(double X,double Y){
 return 16*sin(X*.004+Y*.002)+10*cos(Y*.006-X*.002)+4*sin(X*.011+Y*.015);
}
void ADiver::BeginPlay(){
 Super::BeginPlay();
 SetActorLocation(V(-2100,0,155));
 auto W=GetWorld();
 // Hide the template block on the Entry map, only during play.
 for(TActorIterator<AStaticMeshActor> It(W);It;++It){
  if(It->GetActorLocation().Size2D()<300) It->SetActorHiddenInGame(true);
 }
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

 auto Roof=Batch(TEXT("59DFE6"),true);
 Surface(Roof,TEXT("/Game/Nagi/M_Water03.M_Water03"));
 Roof->SetCastShadow(false);
 Roof->AddInstance(Shape(V(0,0,865),V(14000,14000,50)));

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
 for(int m=0;m<8;m++){
  auto Flecks=Batch(m%2?TEXT("C9FFFF"):TEXT("FFEFCC"));
  Flecks->SetCastShadow(false);
  Plankton.Add(Flecks);
  for(int k=0;k<500;k++){
   double Size=DRange(.44,1.85);
   Flecks->AddInstance(Shape(V(DRange(-3200,3200),DRange(-1900,1900),DRange(56,780)),V(Size,Size,Size)));
  }
 }
 // Sample the same relief used for the walking camera.
 auto FloorMesh=NewObject<UProceduralMeshComponent>(Stage);
 FloorMesh->SetupAttachment(Base);
 FloorMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 FloorMesh->RegisterComponent();
 TArray<V> Points, Normals;
 TArray<int32> Indices;
 TArray<FVector2D> UV;
 for(int row=0;row<=240;row++) for(int col=0;col<=320;col++){
  double X=(col-160)*40.,Y=(row-120)*40.;
  Points.Add(V(X,Y,Seabed(X,Y)));
  Normals.Add(V(Seabed(X-1,Y)-Seabed(X+1,Y),Seabed(X,Y-1)-Seabed(X,Y+1),2).GetSafeNormal());
  UV.Add(FVector2D(X*.01,Y*.01));
  if(row && col){
   int q=row*321+col;
   Indices.Append({q-322,q-1,q,q-322,q,q-321});
  }
 }
 FloorMesh->CreateMeshSection(0,Points,Indices,Normals,UV,TArray<FColor>(),TArray<FProcMeshTangent>(),false);
 FloorMesh->SetMaterial(0,Bed->GetMaterial(0));

 // Separate secondary details for quality comparisons without changing collision.
 auto Fine=[&](const TCHAR* Hex){
  I* C=Batch(Hex);
  C->SetCastShadow(false);
  C->SetCullDistances(0,2350);
  Extras.Add(C);
  return C;
 };
 I* Colors[16];
 const TCHAR* Swatch[]={TEXT("FF385D"),TEXT("FF8342"),TEXT("FFD453"),TEXT("FFF2C0"),
  TEXT("F52494"),TEXT("D887FF"),TEXT("7851DC"),TEXT("FC92AE"),
  TEXT("EE5538"),TEXT("AC265C"),TEXT("FFAE6F"),TEXT("B5E968"),
  TEXT("16BBA2"),TEXT("55DBEF"),TEXT("6769EF"),TEXT("FAD9E9")};
 for(int i=0;i<16;i++){
  Colors[i]=Batch(Swatch[i]);
  Colors[i]->SetCullDistances(0,4400);
 }
 auto Tips=Fine(TEXT("FFEACC"));
 auto Kelp=Fine(TEXT("4A994E"));
 auto Olive=Fine(TEXT("98BB42"));
 auto Shell=Fine(TEXT("FFE1BA"));
 auto Star=Fine(TEXT("EB5022"));
 auto Sand=Fine(TEXT("BDAA87"));
 auto Radial=[](double Angle){return V(cos(Angle),sin(Angle),0);};
 auto Limb=[](I* C,V A,V Delta,double Width){
  C->AddInstance(Shape(A+Delta*.5,V(Delta.Size()+Width*.72,Width,Width),Delta.Rotation()));
 };
 auto Colony=[&](V Root,int Kind,int Hue,double Scale){
  I* Body=Colors[Hue];
  double Spin=R(0,6.28);
  auto Sprig=[&](V A,V Delta,double Diameter){
   Limb(Body,A,Delta,Diameter);
   Tips->AddInstance(Shape(A+Delta,V(Diameter*.86)));
  };
  // Plate, cabbage and scroll corals.
  if(Kind<3){
   Limb(Body,Root,V(0,0,38*Scale),19*Scale);
   for(int i=0;i<7;i++){
    double Angle=Spin+i*2.4;
    double Radius=(Kind==0?52-i*3:29)*Scale;
    V Offset=Radial(Angle)*(Kind==0?9:21)*Scale+V(0,0,(12+i*(Kind==2?8:4))*Scale);
    Body->AddInstance(Shape(Root+Offset,V(2*Radius,Radius*1.43,Scale*8),
      FRotator(Kind==0?R(-9,9):Kind==1?42:21,Angle*57.296,R(-11,11))));
   }
   return;
  }
  // Dome and clustered flower heads.
  if(Kind==3 || Kind==4){
   Body->AddInstance(Shape(Root+V(0,0,14*Scale),V(75,72,57)*Scale));
   for(int i=0;i<13;i++){
    V Axis=Radial(i*2.4+Spin)*sqrt(1.-i*i/169.)+V(0,0,i/13.);
    V Bud=Root+(V(0,0,14)+Axis*30)*Scale;
    Body->AddInstance(Shape(Bud,V(Kind==3?26:19)*Scale));
    if(Kind==4) Tips->AddInstance(Shape(Bud+Axis*9*Scale,V(7*Scale)));
   }
   return;
  }
  // Fan, staghorn, finger, bush and bottlebrush.
  for(int i=0;i<8;i++){
   V Out=Radial(Kind==5?Spin:Spin+i*2.4);
   double Fan=(i-3.5)/3.5;
   double H=Kind==5?123-64*Fan*Fan:Kind==8?R(28,51):R(51,99);
   V Stem=(Out*(Kind==5?Fan*86:R(15,54))+V(0,0,H))*Scale;
   double W=(Kind==7?18:Kind==5?6:10)*Scale;
   Sprig(Root,Stem,W);
   if(Kind==7) continue;
   for(int b=0;b<(Kind==9?5:3);b++){
    V Axis=Kind==5?Out*(b%2?1:-1):Radial(Spin+i+b*2.4);
    V Twig=(Axis*R(11,24)+V(0,0,Kind==9?13:R(18,38)))*Scale;
    V Joint=Root+Stem*(.34+b*(Kind==9?.14:.24));
    Sprig(Joint,Twig,W*.64);
    if(Kind==6) Sprig(Joint+Twig*.62,(V(0,0,20)-Axis*12)*Scale,W*.46);
   }
  }
 };

 // Three shelves on either bank. The middle channel stays open.
 for(int side:{-1,1}) for(int tier=0;tier<3;tier++) for(int j=0;j<24;j++){
  double x=-3000+260*j+R(-93,93);
  double y=Channel(x)+side*(380+tier*467+R(-59,75));
  double r=R(115,171)+tier*38;
  double H=R(79,179)+tier*148+64*sin(x*.003+side+tier);
  H=FMath::Clamp(H,75.,585.);
  double Z=Seabed(x,y);
  Rocks.Add(V(x,y,r));
  Heights.Add(Z+H);
  Stone->AddInstance(Shape(V(x,y,Z-24),V(2*r,2*r,2*(H+24))));
  for(int t=0;t<7;t++){
   double Angle=t*2.4+side;
   double Level=.08+.1*t;
   V Center=V(x,y,Z+H*Level)+Radial(Angle)*r*(.71-.26*Level);
   Stone->AddInstance(Shape(Center,V(r*1.09,r*1.48,H*R(.38,.67)),
    FRotator(R(-16,16),Angle*57.296,R(-8,8))));
  }
  for(int c=0;c<4;c++){
   double Radius=c==0?0:R(.48,.79);
   V Anchor=V(x,y,Z-24+(H+24)*sqrt(1-Radius*Radius)-5)
    +Radial(j+c*2.094)*Radius*r;
   Colony(Anchor,(j*3+c+2*tier+(side+1))%10,(j*5+tier*3+c*3)%16,c==0?R(.86,1.32):R(.48,.86));
  }
 }
 // Distant, simplified reef silhouettes hide the edges of the sand plane.
 for(int j=0;j<148;j++){
  double a=j*6.283185/148;
  V Back(4050*cos(a),2690*sin(a),-70);
  double h=R(280,690);
  Stone->AddInstance(Shape(Back,V(R(570,1040),R(540,850),h*2),FRotator(R(-20,20),a*57.3,0)));
  Colony(Back+V(0,0,h-47),j%3,j%16,1.7);
 }
 for(int j=0;j<970;j++){
  double x=R(-3070,3070),y=Channel(x)+R(-810,810);
  V A(x,y,Seabed(x,y));
  Sand->AddInstance(Shape(A,V(R(5,31),R(5,19),R(3,13))));
  if(j%7==0){
   V Spot(x,Channel(x)+R(-216,216),0);
   Spot.Z=Seabed(x,Spot.Y)+2;
   if(j%3==0){
    for(int k=0;k<5;k++) Limb(Star,Spot,Radial(j+k*1.256637)*14,5);
   }else{
    for(int k=-3;k<=3;k++) Limb(Shell,Spot,Radial(j+k*.22)*12,3.6);
   }
  }
  if(j%2==0){
   A.Y=Channel(x)+(j%4?1:-1)*R(210,690);
   A.Z=Seabed(x,A.Y)-3;
   for(int k=0;k<7;k++){
    V Leaf=Radial(k*2.4+j)*R(9,30)+V(0,0,R(29,88));
    (k%2?Kelp:Olive)->AddInstance(Shape(A+Leaf*.5,V(Leaf.Size()+7,8,2.6),Leaf.Rotation()));
   }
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
 if(PC->WasInputKeyJustPressed(EKeys::H)){
  Rich=!Rich;
  for(auto& Mesh:Extras) Mesh->SetVisibility(Rich);
  for(auto& Dust:Plankton) Dust->SetVisibility(Rich);
 }
 P.Z=FMath::Min(P.Z,775.);
 for(int ri=0;ri<Rocks.Num();ri++){
  V B=Rocks[ri];
  V D(P.X-B.X,P.Y-B.Y,0);
  if(P.Z<Heights[ri]+99 && D.Size()<B.Z*1.22+35) P+=D.GetSafeNormal()*(B.Z*1.22+35-D.Size());
 }
 P.X=FMath::Clamp(P.X,-2900.,2900.);
 P.Y=FMath::Clamp(P.Y,-1700.,1700.);
 double Eye=155+Seabed(P.X,P.Y);
 if(!Swim || P.Z<=Eye){P.Z=Eye;Swim=false;}
 SetActorLocationAndRotation(P,FRotator(Pitch,Yaw,Swim?0:Flow*sin(Phase)*.5));
 FillAudio();
 for(int m=0;m<Plankton.Num();m++){
  const double A=Time*(.22+.024*m)+m*2.4;
  Plankton[m]->SetRelativeLocation(V(69*sin(A),43*cos(A*1.31),39*sin(A*1.54)));
 }

 for(int s=0;s<3;s++){
  auto& Parts=Schools[s];
  for(int n=0;n<18;n++){
   double a=Time*(.15+s*.025)+s*2+n*.34;
   V Q(2060*cos(a),145*sin(a)+115*sin(3*a+n),200+s*98+49*sin(Time+n));
   const int Id=s*18+n;
   V& F=FishPos[Id];
   V& Velocity=FishVel[Id];
   float& Alarm=EscapeTime[Id];
   Q.Y+=Channel(Q.X);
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
   for(int ri=0;ri<Rocks.Num();ri++){
    const V& Rock=Rocks[ri];
    V Ahead=F+Goal*.18-Rock;
    if(Ahead.SizeSquared2D()<FMath::Square(Rock.Z*1.2+34.) && F.Z<Heights[ri]+132)
     Goal.Z=FMath::Max(Goal.Z,395.);
   }
   Velocity+=(Goal-Velocity)*(1.-exp(-Step*(Flee?12.:4.)));
   F+=Velocity*Step;
   F.Z=FMath::Clamp(F.Z,85.,775.);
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
