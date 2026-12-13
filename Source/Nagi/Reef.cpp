#include "Reef.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "Serialization/MemoryReader.h"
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
// The bake stores a signed occupancy grid followed by independently culled
// mesh patches. Both are in world centimetres and share the same zero crossing.
static bool ReadAtoll(AActor* Stage,USceneComponent* Base,UMaterialInterface* Material,TArray<int8>& Field){
 TArray<uint8> Data;
 const FString Path=FPaths::Combine(FPaths::ProjectDir(),TEXT("SourceArt/Atoll06.bin"));
 constexpr int Samples=481*301*53;
 if(!FFileHelper::LoadFileToArray(Data,*Path) || Data.Num()<Samples+8 ||
    FMemory::Memcmp(Data.GetData(),"NAG6",4)!=0) return false;
 FMemoryReader Reader(Data);
 Reader.Seek(4);
 Field.SetNumUninitialized(Samples);
 Reader.Serialize(Field.GetData(),Samples);
 int32 Patches=0;
 Reader<<Patches;
 if(Patches!=48) return false;
 for(int Patch=0;Patch<Patches;Patch++){
  int32 Nv=0,Ni=0;
  Reader<<Nv<<Ni;
  if(Nv<=0 || Ni<=0 || Ni%3 || Nv>200000 || Ni>600000 ||
     Reader.TotalSize()-Reader.Tell()<28LL*Nv+4LL*Ni) return false;
  TArray<V> Vert,Norm;
  TArray<FVector2D> Tex;
  TArray<FProcMeshTangent> Tangents;
  TArray<int32> Tris;
  Vert.Reserve(Nv); Norm.Reserve(Nv); Tex.Reserve(Nv); Tangents.Reserve(Nv);
  for(int i=0;i<Nv;i++){
   float D[7];
   Reader.Serialize(D,sizeof(D));
   V Pos(D[0],D[1],D[2]),N(D[3],D[4],D[5]);
   if(Pos.ContainsNaN() || N.ContainsNaN()) return false;
   const V U=D[6]==0?V(0,1,0):V(1,0,0);
   const V Up=D[6]==2?V(0,1,0):V(0,0,1);
   V T=(U-N*V::DotProduct(N,U)).GetSafeNormal();
   Vert.Add(Pos); Norm.Add(N);
   Tex.Add(FVector2D(V::DotProduct(Pos,U)/1440.,V::DotProduct(Pos,Up)/960.));
   Tangents.Add(FProcMeshTangent(T,V::DotProduct(V::CrossProduct(N,T),Up)<0));
  }
  Tris.SetNumUninitialized(Ni);
  Reader.Serialize(Tris.GetData(),4LL*Ni);
  for(int32 Id:Tris) if(!Vert.IsValidIndex(Id)) return false;
  auto Section=NewObject<UProceduralMeshComponent>(Stage);
  Section->SetupAttachment(Base);
  Section->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Section->RegisterComponent();
  Section->CreateMeshSection(0,Vert,Tris,Norm,Tex,TArray<FColor>(),Tangents,false);
  Section->SetMaterial(0,Material);
 }
 return !Reader.IsError() && Reader.Tell()==Reader.TotalSize();
}

bool ADiver::SolidAt(FVector At) const {
 if(Density.IsEmpty()) return false;
 int X=FMath::RoundToInt((At.X+3840)/16.);
 int Y=FMath::RoundToInt((At.Y+2400)/16.);
 int Z=FMath::RoundToInt((At.Z+64)/16.);
 return X>=0 && X<=480 && Y>=0 && Y<=300 && Z>=0 && Z<=52 &&
        Density[(X*301+Y)*53+Z]>=0;
}
bool ADiver::ClearAt(FVector At,double Radius) const {
 if(SolidAt(At)) return false;
 for(int Axis=0;Axis<3;Axis++){
  V Delta=V::ZeroVector;
  Delta[Axis]=Radius;
  if(SolidAt(At+Delta)||SolidAt(At-Delta)) return false;
 }
 return true;
}

void ADiver::BeginPlay(){
 Super::BeginPlay();
 SetActorLocation(V(-2100,0,155));
 auto W=GetWorld();
 // Entry contains only template geometry. Leave other maps intact.
 if(W->GetMapName().EndsWith(TEXT("Entry"))) for(TActorIterator<AStaticMeshActor> It(W);It;++It){
  It->SetActorHiddenInGame(true);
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
 Fog->SetFogDensity(.38f);
 Fog->SetStartDistance(280.f);
 Fog->SetFogHeightFalloff(.001f);
 Fog->FogInscatteringLuminance=FLinearColor(.004,.135,.324);
 Fog->MarkRenderStateDirty();
 auto Bed=Batch(TEXT("D6C59D"),true);
 Surface(Bed,TEXT("/Game/Nagi/M_Sand051.M_Sand051"));

 auto Roof=Batch(TEXT("59DFE6"),true);
 Surface(Roof,TEXT("/Game/Nagi/M_Water051.M_Water051"));
 Roof->SetCastShadow(false);


 FRandomStream Rand(398);
 auto R=[&](float a,float b){return Rand.FRandRange(a,b);};
 auto Stone=Batch(TEXT("38727A"));
 Surface(Stone,TEXT("/Game/Nagi/M_Rock060.M_Rock060"));
 FRandomStream Detail(275);
 auto DRange=[&](float a,float b){return Detail.FRandRange(a,b);};
 for(int pass=0;pass<3;pass++){
 auto Beams=Batch(TEXT("BFFBFF"));
 Shafts.Add(Beams);
 Beams->SetCastShadow(false);
 if(Surface(Beams,TEXT("/Game/Nagi/M_Rays051.M_Rays051"))){
  const V Axis(.44,.297,-1);
  for(int m=0;m<22;m++){
   V Origin(-3100+m*287,DRange(-890,550),840);
   if(m==7) Origin=V(-1100,-210,840);
   for(int k=0;k<(pass==0?2:1);k++){
    const double Width=DRange(38,173);
    Beams->AddInstance(Shape(Origin+Axis*420+V(DRange(-120,120),k*61,0),
     V(1020,Width,Width),Axis.Rotation()));
   }
  }
 }
 }
 for(int m=0;m<24;m++){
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

 // A downward-facing wave grid. Displacement runs in the vertex shader.
 auto Ocean=NewObject<UProceduralMeshComponent>(Stage);
 Ocean->SetupAttachment(Base);
 Ocean->SetCastShadow(false);
 Ocean->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Ocean->RegisterComponent();
 Ocean->SetBoundsScale(1.12f);
 for(int i=0;i<Points.Num();i++){
  Points[i].Z=840;
  Normals[i]=V(0,0,-1);
 }
 for(int i=0;i<Indices.Num();i+=3) Swap(Indices[i],Indices[i+1]);
 Ocean->CreateMeshSection(0,Points,Indices,Normals,UV,TArray<FColor>(),TArray<FProcMeshTangent>(),false);
 Ocean->SetMaterial(0,Roof->GetMaterial(0));
 WaveGrid=Ocean;
 SeaSkins.Add(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Nagi/M_WaterLow051.M_WaterLow051")));
 SeaSkins.Add(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Nagi/M_WaterMid051.M_WaterMid051")));
 SeaSkins.Add(Roof->GetMaterial(0));

 // Vertex red encodes root-to-tip weight, green selects the soft coral palette.
 TArray<FColor> Pigment;
 Points.Reset(); Normals.Reset(); UV.Reset(); Indices.Reset();
 auto Blade=[&](V Root,double Angle,double H,double Width,bool Soft){
  const V Axis(cos(Angle),sin(Angle),0),Across(-sin(Angle),cos(Angle),0);
  double Curl=DRange(-5,5);
  for(int i=0;i<=7;i++){
   double t=i/7.;
   V Center=Root+V(0,0,H*t)+Axis*(H*(.27*t*t+.056*sin(5*t)*t))+Across*(Curl*sin(6*t)*t);
   double Half=Width*(Soft?.51+.48*t:1.-.95*t*t);
   for(int edge=0;edge<2;edge++){
    Points.Add(Center+Across*(edge?Half:-Half));
    Normals.Add((Axis+V(0,0,.26)).GetSafeNormal());
    UV.Add(FVector2D(edge,t));
    Pigment.Add(FColor(uint8(255*t),Soft?255:0,uint8(124+21*Curl)));
   }
   int q=Points.Num()-1;
   if(i) Indices.Append({q-3,q-1,q,q-3,q,q-2});
  }
 };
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

 if(!ReadAtoll(Stage,Base,Stone->GetMaterial(0),Density)){
  UE_LOG(LogTemp,Error,TEXT("Nagi: invalid SourceArt/Atoll06.bin. Extract the complete archive."));
  Density.Reset();
  return;
 }
 // The top of each column is found from the same samples used to bake the rock.
 auto OnReef=[&](V Guess,V Fallback){
  for(int k=0;k<10;k++){
   V Spot=Guess+Radial(2.4*k)*(k*21.);
   if(FMath::Abs(Spot.Y-Channel(Spot.X))<185 && FMath::Abs(Spot.X-930)>280) continue;
   for(int z=47;z>=6;z--){
    Spot.Z=16*z-64;
    if(SolidAt(Spot)){
     Spot.Z-=2;
     return Spot;
    }
   }
  }
  return Fallback;
 };
 for(int side:{-1,1}) for(int tier=0;tier<3;tier++) for(int j=0;j<24;j++){
  double x=-3000+260*j+R(-93,93);
  double y=Channel(x)+side*(380+tier*467+R(-59,75));
  double r=R(115,171)+tier*38;
  V Top=OnReef(V(x,y,0),V(x,y,Seabed(x,y)));
  Rocks.Add(V(Top.X,Top.Y,r));
  Heights.Add(Top.Z);
  for(int c=0;c<4;c++){
   V Anchor=c==0?Top:OnReef(Top+Radial(j+c*2.094)*R(.48,.79)*r,Top);
   Colony(Anchor,(j*3+c+2*tier+(side+1))%10,(j*5+tier*3+c*3)%16,c==0?R(.86,1.32):R(.48,.86));
  }
 }
 for(int j=0;j<148;j++){
  double a=j*6.283185/148;
  V Back(3490*cos(a),2020*sin(a),0);
  Colony(OnReef(Back,V(Back.X,Back.Y,Seabed(Back.X,Back.Y))),j%3,j%16,1.28);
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
    Blade(A,k*2.4+j,R(37,104),R(2,5),false);
   }
  }
 }
 // Additional, independently culled layers of reef life.
 const TCHAR* Accent[]={TEXT("D52145"),TEXT("FE995D"),TEXT("FFC623"),TEXT("FAE6C3"),
  TEXT("D126AB"),TEXT("A052D9"),TEXT("7835A8"),TEXT("FFBACB"),
  TEXT("F55A2F"),TEXT("983465"),TEXT("FF776C"),TEXT("92D741"),
  TEXT("00AAA0"),TEXT("37C6DC"),TEXT("494CC8"),TEXT("EF987E")};
 for(int layer=0;layer<2;layer++){
  I* Groups[16];
  for(int i=0;i<16;i++){
   Groups[i]=Batch(Accent[i]);
   Groups[i]->SetCullDistances(0,layer?1750:2650);
   Groups[i]->SetCastShadow(layer==0);
   ReefLayers.Add(Groups[i]);
  }
  for(int j=0;j<360;j++){
   int ri=(j*37+layer*17)%Rocks.Num();
   V B=Rocks[ri];
   double Radius=DRange(.35,.93),Angle=DRange(0,6.283);
   double BaseZ=Seabed(B.X,B.Y)-24;
   V A=V(B.X,B.Y,BaseZ+(Heights[ri]-BaseZ)*sqrt(1-Radius*Radius)-4)
       +Radial(Angle)*Radius*B.Z;
   A=OnReef(A,V(B.X,B.Y,Heights[ri]));
   I* Body=Groups[(j*7+ri/3)%16];
   I* Rim=Groups[(j*7+ri/3+1)%16];
   int Form=j%6;
   double Size=DRange(.53,1.13);
   for(int k=0;k<7;k++){
    V Out=Radial(Angle+2.4*k);
    V D=(Out*DRange(9,29)+V(0,0,DRange(19,58)))*Size;
    if(Form==0){ // trumpet sponges
     Limb(Body,A,D,13*Size);
     Rim->AddInstance(Shape(A+D,V(7,17,17)*Size,D.Rotation()));
     Body->AddInstance(Shape(A+D*1.06,V(5,10,10)*Size,D.Rotation()));
    }else if(Form==1){ // folded rosettes
     Body->AddInstance(Shape(A+(Out*15+V(0,0,13))*Size,V(45,28,6)*Size,
        FRotator(35,(Angle+2.4*k)*57.296,17)));
    }else if(Form==2){ // antlers
     Limb(Body,A,D,8*Size);
     for(int h=0;h<3;h++) Limb(Rim,A+D*(.46+.24*h),(Out*(h%2?13:-13)+V(0,0,17))*Size,5*Size);
    }else if(Form==3){ // ribbed brain coral
     Body->AddInstance(Shape(A+V((k-3)*6,0,7)*Size,V(9,45,49-3*(k-3)*(k-3))*Size,
       FRotator(0,0,k*12)));
    }else if(Form==4){ // small low fans
     V Fan=(Radial(Angle)*(k-3)*10+V(0,0,49-3*(k-3)*(k-3)))*Size;
     Limb(Body,A,Fan,6*Size);
     Limb(Rim,A+Fan*.74,V(0,0,16)*Size,4*Size);
    }else{ // clustered polyps
     Limb(Body,A,D*.7,7*Size);
     Rim->AddInstance(Shape(A+D*.7,V(13,13,9)*Size));
    }
   }
  }
 }
 // Crown anemones attached to the leading shelves.
 for(int ri=0;ri<Rocks.Num();ri++){
  V B=Rocks[ri];
  V Root(B.X,B.Y,Heights[ri]-9);
  Root.Y+=B.Y>Channel(B.X)?-.32*B.Z:.32*B.Z;
  Root=OnReef(Root,V(B.X,B.Y,Heights[ri]));
  for(int k=0;k<24;k++)
   Blade(Root+Radial(k*2.4)*(k*.68),k*2.4,DRange(26,61),DRange(1.3,3.3),true);
 }
 auto Garden=NewObject<UProceduralMeshComponent>(Stage);
 Garden->SetupAttachment(Base);
 Garden->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Garden->SetCastShadow(false);
 Garden->RegisterComponent();
 Garden->CreateMeshSection(0,Points,Indices,Normals,UV,Pigment,TArray<FProcMeshTangent>(),false);
 if(auto Leaves=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Nagi/M_Garden051.M_Garden051")))
  Garden->SetMaterial(0,Leaves);
 else Garden->SetMaterial(0,Colors[11]->GetMaterial(0));
 Plants=Garden;

 for(int j=0;j<10;j++){
  V Cap(930+R(-148,148),Channel(930)-240+52*j,0);
  Colony(OnReef(Cap,V(930,0,510)),j%6+1,j+2,.76);
 }
 Bubbles=Batch(TEXT("E6FFFF"));
 Bubbles->SetCastShadow(false);
 Bubbles->SetCullDistances(0,2500);
 if(Surface(Bubbles.Get(),TEXT("/Game/Nagi/M_Bubble051.M_Bubble051"))){
  for(int i=0;i<1500;i++) Bubbles->AddInstance(Shape(V(0,0,-150),V(.01)));
 }
 for(auto Hex:{TEXT("FF7907"),TEXT("FFE02A"),TEXT("275BFA")}){
  TArray<I*> Parts={Batch(Hex),Batch(TEXT("FFF6DC")),Batch(TEXT("FFBD11")),Batch(TEXT("071832")),Batch(Hex),Batch(Hex)};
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
 // Screen percentage is independent of scene complexity.
 int Width=0,Height=0;
 PC->GetViewportSize(Width,Height);
 auto Pressed=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
 if(Pressed(EKeys::Four)) TargetLines=0;
 if(Pressed(EKeys::Five)) TargetLines=1440;
 if(Pressed(EKeys::Six)) TargetLines=1080;
 if(Height>0 && (Height!=PreviousHeight || TargetLines!=PreviousLines)){
  if(PreviousHeight==0) PC->ConsoleCommand(TEXT("ShowFlag.BSP 0"),true);
  double Percent=TargetLines?FMath::Clamp(100.*TargetLines/Height,25.,100.):100.;
  PC->ConsoleCommand(FString::Printf(TEXT("r.ScreenPercentage %.3f"),Percent),true);
  PreviousHeight=Height;
  PreviousLines=TargetLines;
  PC->ClientMessage(FString::Printf(TEXT("NAGI | %dx%d | requested %.1f%%"),Width,Height,Percent));
 }
 if(Pressed(EKeys::Seven)){
  PC->ConsoleCommand(TEXT("stat unit"),true);
  PC->ConsoleCommand(TEXT("stat fps"),true);
 }
 if(Pressed(EKeys::One)||Pressed(EKeys::F1)) Quality=0;
 if(Pressed(EKeys::Two)||Pressed(EKeys::F2)) Quality=1;
 if(Pressed(EKeys::Three)||Pressed(EKeys::F3)) Quality=2;
 if(Pressed(EKeys::H)) Rich=!Rich;
 if(PreviousQuality!=Quality || LastRich!=Rich){
  if(SeaSkins[Quality]) WaveGrid->SetMaterial(0,SeaSkins[Quality].Get());
  for(int i=0;i<Shafts.Num();i++) Shafts[i]->SetVisibility(i<=Quality);
  for(int i=0;i<ReefLayers.Num();i++) ReefLayers[i]->SetVisibility(i<Quality*16);
  for(int i=0;i<Plankton.Num();i++) Plankton[i]->SetVisibility(Rich && i<8*(Quality+1));
  for(auto& Mesh:Extras) Mesh->SetVisibility(Rich);
  Plants->SetVisibility(Rich);
  Bubbles->SetVisibility(Rich);
  PC->ClientMessage(FString::Printf(TEXT("NAGI | %s | details %s"),
   Quality==0?TEXT("Standard"):Quality==1?TEXT("High"):TEXT("Ultra"),Rich?TEXT("ON"):TEXT("OFF")));
  PreviousQuality=Quality;
  LastRich=Rich;
  BubbleClock=1;
 }
 P.Z=FMath::Min(P.Z,775.);
 P.X=FMath::Clamp(P.X,-2900.,2900.);
 P.Y=FMath::Clamp(P.Y,-1700.,1700.);
 // Slide along the wall in short steps, including under overhangs.
 V Safe=Key(EKeys::R)?V(-2100,0,155):GetActorLocation();
 V Travel=P-Safe;
 int Steps=FMath::Clamp(FMath::CeilToInt(Travel.Size()/9.),1,64);
 for(int j=0;j<Steps;j++){
  for(int axis=0;axis<3;axis++){
   V Next=Safe;
   Next[axis]+=Travel[axis]/Steps;
   double FloorEye=155+Seabed(Next.X,Next.Y);
   Next.Z=Swim?FMath::Max(Next.Z,FloorEye):FloorEye;
   if(ClearAt(Next,31.)) Safe=Next;
  }
 }
 P=Safe;
 if(P.Z<=155.01+Seabed(P.X,P.Y)) Swim=false;
 if(Pressed(EKeys::Eight)){P=V(-1110,0,155+Seabed(-1110,0));Yaw=90;Pitch=0;Swim=false;}
 if(Pressed(EKeys::Nine)){P=V(-780,899,184);Yaw=0;Pitch=62;Swim=true;}
 SetActorLocationAndRotation(P,FRotator(Pitch,Yaw,Swim?0:Flow*sin(Phase)*.5));
 FillAudio();
 for(int m=0;m<Plankton.Num();m++){
  const double A=Time*(.22+.024*m)+m*2.4;
  Plankton[m]->SetRelativeLocation(V(69*sin(A),43*cos(A*1.31),39*sin(A*1.54)));
 }

 // Each vent has a staggered plume. Exhalations stay in world space.
 BubbleClock+=Dt;
 if(Rich && Bubbles->GetInstanceCount()>0 && BubbleClock>=1.f/60.f){
  BubbleClock=0;
  const int Count=Quality==0?300:Quality==1?750:1500;
  BubbleTransforms.Reset();
  int Cycle=int(Time/2.37f);
  if(Cycle!=LastCycle){
   BreathOrigin=P+FRotator(Pitch,Yaw,0).RotateVector(V(65,46,-25));
   LastCycle=Cycle;
  }
  for(int i=0;i<Count;i++){
   int vent=(i*37)%48;
   int ri=vent<24?vent:vent+48;
   V B=Rocks[ri];
   double Age=fmod(Time*(.089+.006*(i%11))+i*.618034,1.);
   double Start=Heights[ri]+6;
   double Z=Start+Age*(838-Start);
   double Size=(i%19==0?8.:1.5+i%5)*FMath::Min(1.,Age*13.);
   double Wave=Time*1.12+B.X*.012+B.Y*.007;
   V At(B.X+23*sin(i+Age*8)+Age*57*sin(Wave),B.Y+16*cos(i+Age*11)+Age*38*cos(Wave),Z);
   if(i<16){
    double Life=Time-Cycle*2.37-i*.033;
    At=BreathOrigin+V(7*sin(i+Life*4),10*cos(i+Life*2),Life*(69+i*3));
    Size=(Life>0 && Life<2)?(1+i%5)*.57*FMath::Min(1.,(2-Life)*3.):.01;
   }else if(i<38){
    double Life=fmod(Time*1.21+i*.618,1.);
    At=P+FRotator(0,Yaw,0).RotateVector(V(58-Life*138,(i%2?1:-1)*(39+13*Life),-64+Life*104));
    Size=Swim?Flow*(2+i%4)*sin(3.14159*Life):.01;
   }else if(i%4==0){
    At=V(-3000+fmod(i*1313.,6000.)+42*sin(Wave),-1450+fmod(i*757.,2900.),50+Age*788);
    Size*=.47;
   }
   Size=FMath::Max(.01,Size*FMath::Clamp((822-At.Z)/28.,0.,1.));
   BubbleTransforms.Add(Shape(At,V(Size,Size,Size*(.87+.12*sin(Time*6+i)))));
  }
  for(int i=Count;i<LastCount;i++) BubbleTransforms.Add(Shape(V(0,0,-150),V(.01)));
  LastCount=Count;
  Bubbles->BatchUpdateInstancesTransforms(0,BubbleTransforms,false,true,true);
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
   if(!ClearAt(F+Goal*.19,23.)){
    V Escape(0,Channel(F.X)-F.Y,212-F.Z);
    Goal=(Escape.GetSafeNormal()*340+V(Cruise.X*.42,0,0));
   }
   Velocity+=(Goal-Velocity)*(1.-exp(-Step*(Flee?12.:4.)));
   if(!ClearAt(F,19.)) F=V(F.X,Channel(F.X),203);
   for(int axis=0;axis<3;axis++){
    V Next=F;
    Next[axis]+=Velocity[axis]*Step;
    if(ClearAt(Next,19.)) F=Next;
    else Velocity[axis]*=-.5;
   }
   F.Z=FMath::Clamp(F.Z,85.,775.);
   F.X=FMath::Clamp(F.X,-2850.,2850.);
   F.Y=FMath::Clamp(F.Y,-1700.,1700.);
   Q=F;
   FRotator Rot=Velocity.Rotation();
   TailPhase[Id]+=Dt*(Flee?23.f:10.f);
   auto Part=[&](int i,V Offset,V Size,double Swing=0){
    Parts[i]->UpdateInstanceTransform(n,Shape(Q+Rot.RotateVector(Offset),Size,Rot+FRotator(0,Swing,0)),false,n==17);
   };
   for(int side:{-1,1})
    Part(side<0?4:5,V(1,side*9,-3),V(13,5,3),side*(32+24*sin(TailPhase[Id])));
   Part(0,V::ZeroVector,V(44,14,23));
   Part(1,V(6,0,0),V(6,14.6,23));
   Part(2,V(-23,3*sin(TailPhase[Id]),0),V(14,4,20),24*sin(TailPhase[Id]));
   Part(3,V(13,0,3),V(4,13,4));
  }
 }
}
