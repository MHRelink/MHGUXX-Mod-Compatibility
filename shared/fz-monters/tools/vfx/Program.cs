// Offline writer for Effekseer 1.80.8, compiled alongside EffekseerCore.
// Positions and velocities use GU world units and a 60 Hz clock.
using System;
using System.IO;
using Effekseer;
using Effekseer.Data;
using Effekseer.Data.Value;
using Path = System.IO.Path;

class FzParticles
{
    static string root, folder;
    static void Start(int port)
    {
        Core.New();
        Core.Root.ClearChildren();
        folder = Path.Combine(root, port.ToString());
        Core.Root.SetFullPath(Path.Combine(folder,"scene.efkefc"));
    }
    static void Save(string name)
    {
        var bytes = new Effekseer.Binary.Exporter().Export(Core.Root, 1.0f);
        if (BitConverter.ToInt32(bytes,4) != 1810) throw new Exception("Expected SKFE 1810");
        using var output = new BinaryWriter(File.Create(Path.Combine(folder,name+".efkefc")));
        output.Write(0x454b4645);
        output.Write(1);
        output.Write(0x5f4e4942);
        output.Write(bytes.Length);
        output.Write(bytes);
        Console.WriteLine($"{name}  {Core.Root.Children.Count} layers  {bytes.Length} bytes");
    }
    static void Range(FloatWithRandom value,float center,float radius=0)
    {
        value.SetCenter(center);
        value.SetAmplitude(radius);
    }
    static void Vector(Vector3DWithRandom v,float x,float y,float z,float dx=0,float dy=0,float dz=0)
    {
        Range(v.X,x,dx);
        Range(v.Y,y,dy);
        Range(v.Z,z,dz);
    }

    // Each node has a finite generation count and independent PVA curves.
    static Node Layer(string name, int count, float interval, int life, int fade, uint rgba,
                      float width, float height, float growth, float spin, bool glow=false)
    {
        var n=Core.Root.AddChild();
        var timing=n.CommonValues;
        timing.MaxGeneration.Value.SetValue(count);
        timing.MaxGeneration.Infinite.SetValue(false);
        timing.Life.SetCenter(life);
        timing.Life.SetAmplitude(life/7);
        Range(timing.Generation.GenerationTime,interval);
        var render=n.RendererCommonValues;
        string file=Path.Combine(folder,name+".png");
        if (!File.Exists(file)) throw new FileNotFoundException(file);
        render.ColorTexture.SetAbsolutePath(file);
        render.AlphaBlend.SetValue(glow ? AlphaBlendType.Add : AlphaBlendType.Blend);
        render.Wrap.SetValue(RendererCommonValues.WrapType.Clamp);
        render.ZTest.SetValue(true);
        render.ZWrite.SetValue(false);
        render.FadeInType.SetValue(RendererCommonValues.FadeInMethod.Use);
        render.FadeIn.Frame.SetValue(glow?1:2);
        render.FadeOutType.SetValue(RendererCommonValues.FadeOutMethod.WithinLifetime);
        render.FadeOut.Frame.SetValue(fade);
        n.DrawingValues.Type.SetValue(RendererValues.ParamaterType.Sprite);
        n.DrawingValues.Sprite.Billboard.SetValue(RendererValues.BillboardType.RotatedBillboard);
        n.DrawingValues.ColorAll.Fixed.SetValue((int)(rgba>>24), (int)(rgba>>16&255), (int)(rgba>>8&255), (int)(rgba&255));
        n.LocationValues.Type.SetValue(LocationValues.ParamaterType.PVA);
        n.RotationValues.Type.SetValue(RotationValues.ParamaterType.PVA);
        Range(n.RotationValues.PVA.Rotation.Z,0,180);
        Range(n.RotationValues.PVA.Velocity.Z,0,spin);
        n.ScalingValues.Type.SetValue(ScaleValues.ParamaterType.PVA);
        Vector(n.ScalingValues.PVA.Scale,width,height,1,width*.27f,height*.23f);
        Vector(n.ScalingValues.PVA.Velocity,growth,growth*height/width,0);
        return n;
    }

    static void Scatter(Node n,float radius,float height,float speed,float lift,float gravity,float depth=1)
    {
        var p=n.LocationValues.PVA;
        Vector(p.Location,0,height,0,radius,height*.55f,radius*depth);
        Vector(p.Velocity,0,lift,0,speed,lift*.65f,speed*depth);
        Vector(p.Acceleration,0,-gravity,0);
    }

    static void Main(string[] args)
    {
        root=Path.GetFullPath(args[0]);
        Core.Initialize();
        Start(0);
        Scatter(Layer("flake",12,.28f,27,10,0xcef4fff0,64,54,-.84f,12),180,62,16,18,1.24f,.64f);
        Scatter(Layer("chip",9,.34f,32,13,0x9adfffe0,95,76,-1.1f,15),145,85,14,17,1.06f,.58f);
        Scatter(Layer("frost",8,.63f,18,12,0x9bdcffa0,76,115,-2,3,true),230,120,13,6,.18f);
        Save("shatter");
        Start(1);
        Scatter(Layer("snow",6,1.5f,30,20,0xdaf7ffd2,164,160,3,2),68,34,5,4,.08f);
        Scatter(Layer("frost",5,1.25f,16,11,0x9edaff9c,68,90,-1,1,true),74,42,4,4,.16f);
        Save("rime");
        Start(2);
        Scatter(Layer("spray",6,.83f,24,16,0xc1cedb70,112,74,5,2),175,23,9,4,.23f);
        Scatter(Layer("shine",12,.4f,19,9,0xe8f5ffd8,36,58,-.88f,8,true),130,35,13,11,1);
        Save("splash");
        Start(3);
        Scatter(Layer("streak",4,.9f,12,8,0xcde5ff80,174,54,3,6,true),72,44,5,4,.18f);
        Scatter(Layer("shine",6,.73f,19,11,0xe0f1ffe6,48,93,-1,4,true),86,55,7,5,.35f);
        Save("edge");
        Start(4);
        Scatter(Layer("cloud",5,.7f,27,19,0xc8c8ff71,154,95,5,2),108,17,6,3,.032f);
        Scatter(Layer("swirl",1,1,20,17,0xc8dcff78,128,88,6,5),12,46,1,2,.022f);
        Scatter(Layer("dust",9,1,34,19,0xe8ebffef,110,130,2,3,true),136,34,4,4,.086f);
        Save("sleep");
        Start(5);
        Scatter(Layer("drift",4,1.1f,18,12,0xc8dcff68,88,48,2,2),36,10,3,1,.04f);
        Scatter(Layer("dust",5,1,20,12,0xf0f5ffef,96,98,2,4,true),45,9,3,2,.06f);
        Save("breath");
    }
}
