#include "pch.h"
#include "cpu/GPUMath.h"
#include "FileIO.h"
#include "Notary.h"
#include <filesystem>
#include "TestHelpers.h"

namespace ParallelNotary {

    TEST(SHA256Tests, AllZeros_64bytes)
    {
        uint8_t  h_input[64] = { 0 };
        uint64_t h_hash[4] = { 0, 0, 0, 0 };

        SHA256HashWrapper_CPU(h_input, 64, h_hash);

        // Python: hashlib.sha256(bytes(64)).hexdigest()
        // = f5a5fd42d16a20302798ef6ed309979b43003d2320d9f0e8ea9831a92759fb4b
        EXPECT_EQ(h_hash[0], 0xF5A5FD42D16A2030ULL);
        EXPECT_EQ(h_hash[1], 0x2798EF6ED309979BULL);
        EXPECT_EQ(h_hash[2], 0x43003D2320D9F0E8ULL);
        EXPECT_EQ(h_hash[3], 0xEA9831A92759FB4BULL);
    }

    TEST(SHA256Tests, AllZeros_256bytes)
    {
        uint8_t  h_input[256] = { 0 };
        uint64_t h_hash[4] = { 0, 0, 0, 0 };

        SHA256HashWrapper_CPU(h_input, 256, h_hash);

        // Python: hashlib.sha256(bytes(256)).hexdigest()
        // = 5341e6b2646979a70e57653007a1f310169421ec9bdd9f1a5648f75ade005af1
        EXPECT_EQ(h_hash[0], 0x5341E6B2646979A7ULL);
        EXPECT_EQ(h_hash[1], 0x0E57653007A1F310ULL);
        EXPECT_EQ(h_hash[2], 0x169421EC9BDD9F1AULL);
        EXPECT_EQ(h_hash[3], 0x5648F75ADE005AF1ULL);
    }

    TEST(SHA256Tests, AllZeros_1024bytes)
    {
        uint8_t  h_input[1024] = { 0 };
        uint64_t h_hash[4] = { 0, 0, 0, 0 };

        SHA256HashWrapper_CPU(h_input, 1024, h_hash);

        // Python: hashlib.sha256(bytes(1024)).hexdigest()
        // = 5f70bf18a086007016e948b04aed3b82103a36bea41755b6cddfaf10ace3c6ef
        EXPECT_EQ(h_hash[0], 0x5F70BF18A0860070ULL);
        EXPECT_EQ(h_hash[1], 0x16E948B04AED3B82ULL);
        EXPECT_EQ(h_hash[2], 0x103A36BEA41755B6ULL);
        EXPECT_EQ(h_hash[3], 0xCDDFAF10ACE3C6EFULL);
    }

    TEST(SHA256Tests, Sequential_1024bytes)
    {
        uint8_t h_input[1024];
        for (int i = 0; i < 1024; i++)
            h_input[i] = i % 256;
        uint64_t h_hash[4] = { 0, 0, 0, 0 };

        SHA256HashWrapper_CPU(h_input, 1024, h_hash);

        // Python: hashlib.sha256(bytes(range(256)) * 4).hexdigest()
        // = 785b0751fc2c53dc14a4ce3d800e69ef9ce1009eb327ccf458afe09c242c26c9
        EXPECT_EQ(h_hash[0], 0x785B0751FC2C53DCULL);
        EXPECT_EQ(h_hash[1], 0x14A4CE3D800E69EFULL);
        EXPECT_EQ(h_hash[2], 0x9CE1009EB327CCF4ULL);
        EXPECT_EQ(h_hash[3], 0x58AFE09C242C26C9ULL);
    }

    TEST(SHA256Tests, Alternating_1024bytes)
    {
        uint8_t h_input[1024];
        for (int i = 0; i < 1024; i++)
            h_input[i] = (i % 2 == 0) ? 0xAA : 0x55;
        uint64_t h_hash[4] = { 0, 0, 0, 0 };

        SHA256HashWrapper_CPU(h_input, 1024, h_hash);

        // Python: hashlib.sha256(bytes([0xAA, 0x55] * 512)).hexdigest()
        // = d4576a496a9c31503534882c0b7d4cc82afbcc67d59e8a3485eed782b653ae7f
        EXPECT_EQ(h_hash[0], 0xD4576A496A9C3150ULL);
        EXPECT_EQ(h_hash[1], 0x3534882C0B7D4CC8ULL);
        EXPECT_EQ(h_hash[2], 0x2AFBCC67D59E8A34ULL);
        EXPECT_EQ(h_hash[3], 0x85EED782B653AE7FULL);
    }

    TEST(SHA256Tests, AllFF_1024bytes)
    {
        uint8_t h_input[1024];
        memset(h_input, 0xFF, 1024);
        uint64_t h_hash[4] = { 0, 0, 0, 0 };

        SHA256HashWrapper_CPU(h_input, 1024, h_hash);

        // Python: hashlib.sha256(bytes([0xFF] * 1024)).hexdigest()
        // = 5f4ecdb7b71c3e403983fe405cddcdc2f2576b655fdb3e80d94a6f7c32e58bc2
        EXPECT_EQ(h_hash[0], 0x5F4ECDB7B71C3E40ULL);
        EXPECT_EQ(h_hash[1], 0x3983FE405CDDCDC2ULL);
        EXPECT_EQ(h_hash[2], 0xF2576B655FDB3E80ULL);
        EXPECT_EQ(h_hash[3], 0xD94A6F7C32E58BC2ULL);
    }

    TEST(SHA256Tests, ReadFromFile_1024bytes)
    {
        std::vector<uint8_t> data = FileIO::ReadFile(GetTestDataPath("hash/test_invoice.bin"),
            Notary::GetConfig().max_file_size);

        ASSERT_EQ(data.size(), 1024);

        uint64_t h_hash[4] = { 0, 0, 0, 0 };
        SHA256HashWrapper_CPU(data.data(), 1024, h_hash);

        // Python: hashlib.sha256(open('test_invoice.bin','rb').read()).hexdigest()
        // = 785b0751fc2c53dc14a4ce3d800e69ef9ce1009eb327ccf458afe09c242c26c9
        EXPECT_EQ(h_hash[0], 0x785B0751FC2C53DCULL);
        EXPECT_EQ(h_hash[1], 0x14A4CE3D800E69EFULL);
        EXPECT_EQ(h_hash[2], 0x9CE1009EB327CCF4ULL);
        EXPECT_EQ(h_hash[3], 0x58AFE09C242C26C9ULL);
    }

    TEST(SHA256Tests, Sequential_100bytes)
    {
        uint8_t h_input[100];
        for (int i = 0; i < 100; i++)
            h_input[i] = i % 256;
        uint64_t h_hash[4] = { 0, 0, 0, 0 };

        SHA256HashWrapper_CPU(h_input, 100, h_hash);

        // Python: hashlib.sha256(bytes(range(100))).hexdigest()
        // = bce0aff19cf5aa6a7469a30d61d04e4376e4bbf6381052ee9e7f33925c954d52
        EXPECT_EQ(h_hash[0], 0xBCE0AFF19CF5AA6AULL);
        EXPECT_EQ(h_hash[1], 0x7469A30D61D04E43ULL);
        EXPECT_EQ(h_hash[2], 0x76E4BBF6381052EEULL);
        EXPECT_EQ(h_hash[3], 0x9E7F33925C954D52ULL);
    }

    TEST(SHA256Tests, AllAB_500bytes)
    {
        uint8_t h_input[500];
        memset(h_input, 0xAB, 500);
        uint64_t h_hash[4] = { 0, 0, 0, 0 };

        SHA256HashWrapper_CPU(h_input, 500, h_hash);

        // Python: hashlib.sha256(bytes([0xAB] * 500)).hexdigest()
        // = 140f20374e4deb7173231b17748bf27f40f4896a4c5fd956825843f6afbd72e7
        EXPECT_EQ(h_hash[0], 0x140F20374E4DEB71ULL);
        EXPECT_EQ(h_hash[1], 0x73231B17748BF27FULL);
        EXPECT_EQ(h_hash[2], 0x40F4896A4C5FD956ULL);
        EXPECT_EQ(h_hash[3], 0x825843F6AFBD72E7ULL);
    }

    TEST(SHA256Tests, All7F_1000bytes)
    {
        uint8_t h_input[1000];
        memset(h_input, 0x7F, 1000);
        uint64_t h_hash[4] = { 0, 0, 0, 0 };

        SHA256HashWrapper_CPU(h_input, 1000, h_hash);

        // Python: hashlib.sha256(bytes([0x7F] * 1000)).hexdigest()
        // = 10fbfba6b30d4c08e89cf2a49a5669dd1e989fbdce2a70f6760305aa05302caf
        EXPECT_EQ(h_hash[0], 0x10FBFBA6B30D4C08ULL);
        EXPECT_EQ(h_hash[1], 0xE89CF2A49A5669DDULL);
        EXPECT_EQ(h_hash[2], 0x1E989FBDCE2A70F6ULL);
        EXPECT_EQ(h_hash[3], 0x760305AA05302CAFULL);
    }

    TEST(SHA256Tests, BatchHash_MatchesSingleHash)
    {
        // Use our 5 invoice files
        std::vector<std::vector<uint8_t>> inputs;
        inputs.push_back(FileIO::ReadFile(GetTestDataPath("batch/invoice_001.txt"), Notary::GetConfig().max_file_size));
        inputs.push_back(FileIO::ReadFile(GetTestDataPath("batch/invoice_002.txt"), Notary::GetConfig().max_file_size));
        inputs.push_back(FileIO::ReadFile(GetTestDataPath("batch/invoice_003.txt"), Notary::GetConfig().max_file_size));
        inputs.push_back(FileIO::ReadFile(GetTestDataPath("batch/invoice_004.txt"), Notary::GetConfig().max_file_size));
        inputs.push_back(FileIO::ReadFile(GetTestDataPath("batch/invoice_005.txt"), Notary::GetConfig().max_file_size));

        uint32_t num_files = 5;
        uint64_t h_hashes[5 * 4] = { 0 };

        // Batch hash all 5 files
        SHA256BatchWrapper_CPU(inputs, h_hashes, num_files, Notary::GetConfig().threads_per_block);

        // Compare each result against single-file hash
        for (uint32_t i = 0; i < num_files; i++)
        {
            uint64_t single_hash[4] = { 0, 0, 0, 0 };
            SHA256HashWrapper_CPU(inputs[i].data(), inputs[i].size(), single_hash);

            EXPECT_EQ(h_hashes[i * 4 + 0], single_hash[0]) << "File " << i << " hash[0] mismatch";
            EXPECT_EQ(h_hashes[i * 4 + 1], single_hash[1]) << "File " << i << " hash[1] mismatch";
            EXPECT_EQ(h_hashes[i * 4 + 2], single_hash[2]) << "File " << i << " hash[2] mismatch";
            EXPECT_EQ(h_hashes[i * 4 + 3], single_hash[3]) << "File " << i << " hash[3] mismatch";
        }
    }
    TEST(SHA256Tests, ReadFromFile_TextFile_62bytes)
    {
        std::vector<uint8_t> data = FileIO::ReadFile(GetTestDataPath("hash/test_receipt.txt"),
            Notary::GetConfig().max_file_size);
        ASSERT_FALSE(data.empty());

        uint64_t h_hash[4] = { 0, 0, 0, 0 };
        SHA256HashWrapper_CPU(data.data(), data.size(), h_hash);

#ifdef _WIN32
        EXPECT_EQ(h_hash[0], 0x69AA06875CB97EEDULL);
        EXPECT_EQ(h_hash[1], 0xC97C5855DC74FD5CULL);
        EXPECT_EQ(h_hash[2], 0x2D0DC31AAB78AAB2ULL);
        EXPECT_EQ(h_hash[3], 0xD32F2E0164136287ULL);
#else
        // hashlib.sha256(open('test_receipt.txt','rb').read()).hexdigest()
        // = 9cd9b7ed36392eb506e5641517bef6656d3f53017eecac57c1c36c4c38600971
        EXPECT_EQ(h_hash[0], 0x9CD9B7ED36392EB5ULL);
        EXPECT_EQ(h_hash[1], 0x06E5641517BEF665ULL);
        EXPECT_EQ(h_hash[2], 0x6D3F53017EECAC57ULL);
        EXPECT_EQ(h_hash[3], 0xC1C36C4C38600971ULL);
#endif

    }

    TEST(SHA256Tests, BatchHash_KnownValues)
    {
        std::vector<std::vector<uint8_t>> inputs;
        inputs.push_back(FileIO::ReadFile(GetTestDataPath("batch/invoice_001.txt"), Notary::GetConfig().max_file_size));
        inputs.push_back(FileIO::ReadFile(GetTestDataPath("batch/invoice_002.txt"), Notary::GetConfig().max_file_size));
        inputs.push_back(FileIO::ReadFile(GetTestDataPath("batch/invoice_003.txt"), Notary::GetConfig().max_file_size));
        inputs.push_back(FileIO::ReadFile(GetTestDataPath("batch/invoice_004.txt"), Notary::GetConfig().max_file_size));
        inputs.push_back(FileIO::ReadFile(GetTestDataPath("batch/invoice_005.txt"), Notary::GetConfig().max_file_size));

        uint32_t num_files = 5;
        uint64_t h_hashes[5 * 4] = { 0 };

        SHA256BatchWrapper_CPU(inputs, h_hashes, num_files, Notary::GetConfig().threads_per_block);

#ifdef _WIN32
        // invoice_001.txt: fcb065ff8776efa7c68433000b54ce7bfb19972797d876f6fa0613d5667ad429
        EXPECT_EQ(h_hashes[0], 0xFCB065FF8776EFA7ULL);
        EXPECT_EQ(h_hashes[1], 0xC68433000B54CE7BULL);
        EXPECT_EQ(h_hashes[2], 0xFB19972797D876F6ULL);
        EXPECT_EQ(h_hashes[3], 0xFA0613D5667AD429ULL);

        // invoice_002.txt: 3ee19e8bdb2100682d4d000a2c646ab4c1da0a5881427c134b988571f47baf68
        EXPECT_EQ(h_hashes[4], 0x3EE19E8BDB210068ULL);
        EXPECT_EQ(h_hashes[5], 0x2D4D000A2C646AB4ULL);
        EXPECT_EQ(h_hashes[6], 0xC1DA0A5881427C13ULL);
        EXPECT_EQ(h_hashes[7], 0x4B988571F47BAF68ULL);

        // invoice_003.txt: 68842003f00c34013bb9ea30e7ab6dc753ee1206a33f232d6e6fd4da38b95f22
        EXPECT_EQ(h_hashes[8], 0x68842003F00C3401ULL);
        EXPECT_EQ(h_hashes[9], 0x3BB9EA30E7AB6DC7ULL);
        EXPECT_EQ(h_hashes[10], 0x53EE1206A33F232DULL);
        EXPECT_EQ(h_hashes[11], 0x6E6FD4DA38B95F22ULL);

        // invoice_004.txt: edd1a85aab6c8a611820f3a3eaf8d98d6109136a85fa97d481713555c68d2ddc
        EXPECT_EQ(h_hashes[12], 0xEDD1A85AAB6C8A61ULL);
        EXPECT_EQ(h_hashes[13], 0x1820F3A3EAF8D98DULL);
        EXPECT_EQ(h_hashes[14], 0x6109136A85FA97D4ULL);
        EXPECT_EQ(h_hashes[15], 0x81713555C68D2DDCULL);

        // invoice_005.txt: 270d776e9b12a1eeb7055c8c314d8191655645f8a5bdb42bedbeff1a0c99b680
        EXPECT_EQ(h_hashes[16], 0x270D776E9B12A1EEULL);
        EXPECT_EQ(h_hashes[17], 0xB7055C8C314D8191ULL);
        EXPECT_EQ(h_hashes[18], 0x655645F8A5BDB42BULL);
        EXPECT_EQ(h_hashes[19], 0xEDBEFF1A0C99B680ULL);
#else
        // invoice_001.txt: fffe52228b361aa8b7d170019308e90e8d7c554695dc4fafb9cb5187a4f2d128
        EXPECT_EQ(h_hashes[0], 0xFFFE52228B361AA8ULL);
        EXPECT_EQ(h_hashes[1], 0xB7D170019308E90EULL);
        EXPECT_EQ(h_hashes[2], 0x8D7C554695DC4FAFULL);
        EXPECT_EQ(h_hashes[3], 0xB9CB5187A4F2D128ULL);

        // invoice_002.txt: aefc02a4ae3b1e5122a7db24a809fda289effe65dbc7475dcef3ac78b95e25ef
        EXPECT_EQ(h_hashes[4], 0xAEFC02A4AE3B1E51ULL);
        EXPECT_EQ(h_hashes[5], 0x22A7DB24A809FDA2ULL);
        EXPECT_EQ(h_hashes[6], 0x89EFFE65DBC7475DULL);
        EXPECT_EQ(h_hashes[7], 0xCEF3AC78B95E25EFULL);

        // invoice_003.txt: 13d017ad00d1ac318edf7c0b1ed31d2502c3fc7f2f22055b576c8e77ead33cf1
        EXPECT_EQ(h_hashes[8], 0x13D017AD00D1AC31ULL);
        EXPECT_EQ(h_hashes[9], 0x8EDF7C0B1ED31D25ULL);
        EXPECT_EQ(h_hashes[10], 0x02C3FC7F2F22055BULL);
        EXPECT_EQ(h_hashes[11], 0x576C8E77EAD33CF1ULL);

        // invoice_004.txt: 002e0ec2417e764466ad55e27f778333dd317879ff226b6f16d622a5b8bdb289
        EXPECT_EQ(h_hashes[12], 0x002E0EC2417E7644ULL);
        EXPECT_EQ(h_hashes[13], 0x66AD55E27F778333ULL);
        EXPECT_EQ(h_hashes[14], 0xDD317879FF226B6FULL);
        EXPECT_EQ(h_hashes[15], 0x16D622A5B8BDB289ULL);

        // invoice_005.txt: 8130624958423ca6c875b171d0e6b394f769f222c4e700c636494a0040604066
        EXPECT_EQ(h_hashes[16], 0x8130624958423CA6ULL);
        EXPECT_EQ(h_hashes[17], 0xC875B171D0E6B394ULL);
        EXPECT_EQ(h_hashes[18], 0xF769F222C4E700C6ULL);
        EXPECT_EQ(h_hashes[19], 0x36494A0040604066ULL);
#endif

    }

} // namespace ParallelNotary