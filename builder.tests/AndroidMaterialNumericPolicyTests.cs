using helengine;
using helengine.android.builder;
using helengine.baseplatform.Requests;

namespace helengine.android.builder.tests;

/// <summary>Verifies Android material cooking writes the numeric contract requested by the consuming build.</summary>
public sealed class AndroidMaterialNumericPolicyTests {
    /// <summary>Cooks one standard material under each supported policy and reads the policy back from the cooked payload.</summary>
    /// <param name="storageBits">Requested real storage width.</param>
    /// <param name="arithmeticBits">Requested real arithmetic width.</param>
    [Theory]
    [InlineData(32, 32)]
    [InlineData(64, 64)]
    public void CookMaterial_WritesRequestedNumericPolicy(int storageBits, int arithmeticBits) {
        var request = new PlatformMaterialCookRequest(
            "material-id", "materials/sample.hemat", "android", "debug", "vulkan", "standard-shader",
            new Dictionary<string, string> { ["base-color"] = "#80402010" },
            new NumericPrecisionPolicy(storageBits, arithmeticBits));

        byte[] cooked = new AndroidPlatformAssetBuilder().CookMaterial(request).CookedMaterialBytes;

        using var stream = new MemoryStream(cooked, false);
        EngineBinaryHeader header = EngineBinaryHeaderSerializer.Read(stream);
        using EngineBinaryReader reader = EngineBinaryReader.Create(stream, header.Endianness);
        NumericPrecisionPolicy written = RealBinaryCodec.ReadPolicy(reader);
        Assert.Equal(storageBits, written.StorageBits);
        Assert.Equal(arithmeticBits, written.ArithmeticBits);

        var material = Assert.IsType<PlatformMaterialAsset>(global::helengine.files.AssetSerializer.DeserializeFromBytes(cooked));
        Assert.Equal("material-id", material.Id);
        Assert.Equal((byte)0x80, material.BaseColorR);
        Assert.Equal((byte)0x10, material.BaseColorA);
    }
}
