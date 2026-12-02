#include <gtest/gtest.h>
#include <DSTfits/FITShdu.h>
#include <DSTfits/FITSimg.h>
#include <DSTfits/FITSexception.h>
#include <DSTfits/FITSmanager.h>

#include <string>
#include <limits>
#include <fstream>
#include <cstdio>
#include <cstdlib>
#include <numeric>
#include <type_traits>
#include <cmath>
#include <filesystem>
#include <algorithm>
#include <chrono>
#include <functional>
#include <map>
#include <vector>

using namespace DSL;

template<typename T>
static double eps_for_type()
{
    if constexpr (std::is_floating_point<T>::value) return 1e-6;
    return 0.0; // exact for integers (mean compared as double with no tolerance)
}

template <typename T>
class FITSimgStatsTest : public ::testing::Test
{
    protected:
        using value_type = T;
        static size_t N() { return 21; }
        
        std::string MakeFilename() const
        {
            std::ostringstream ss;
            ss << "testdata/stat_test_" << typeid(T).name() << ".fits";
            return ss.str();
        }
        void EnsureOutDir() const { std::filesystem::create_directories("testdata"); }
};

TEST(FITSimg, Create_BYTE)
{
    verbose = verboseLevel::VERBOSE_NONE;

    size_t N = ((verbose&verboseLevel::VERBOSE_DEBUG)==verboseLevel::VERBOSE_DEBUG)?10:256;
    FITSimg<uint8_t> img(2,{N,N});
    EXPECT_EQ(img.Size(1), N);
    EXPECT_EQ(img.Size(2), N);

    std::valarray<uint8_t>* data = img.GetData<uint8_t>();
    ASSERT_NE(data, nullptr);
    EXPECT_EQ(img.Nelements(),data->size());
    
    uint8_t k = 0;
    uint8_t N2=0,NN2=0,NN=0;
    for(size_t j=0; j<img.Size(2); j++)
    {
        for(size_t i=0; i<img.Size(1); i++)
        {
            (*data)[i+j*img.Size(1)] = static_cast<uint8_t>(k);
            if(i+j*img.Size(1) == N/2) N2 = k;
            if(i+j*img.Size(1) == N*N/2) NN2 = k;
            if(i+j*img.Size(1) == N*N-1) NN = k;
        }
        k++;
    }

    EXPECT_EQ(img[N/2]    ,N2 );
    EXPECT_EQ(img[N*N/2]  ,NN2);
    EXPECT_EQ(img[N*N-1]  ,NN );

    img.Write("testdata/test_byte.fits", true);
    FITSmanager ff("testdata/test_byte.fits");
    EXPECT_TRUE(ff.isOpen());
    std::shared_ptr<FITScube> rimg = ff.GetPrimary();
    EXPECT_NE(rimg, nullptr);
    EXPECT_EQ(rimg->Size(1), 256);
    EXPECT_EQ(rimg->Size(2), 256);

    std::valarray<uint8_t>* rdata = rimg->GetData<uint8_t>();
    ASSERT_NE(rdata, nullptr);
    EXPECT_EQ(rimg->Nelements(),rdata->size());

    if((verbose & verboseLevel::VERBOSE_DEBUG) == verboseLevel::VERBOSE_DEBUG)
    {
        for(size_t i=0; i < rdata->size(); ++i) std::cout<<"["<<i<<"]"<<(*rdata)[i]<<"   ";
        std::cout<<std::endl;
    }

    EXPECT_EQ((*rdata)[N/2],    N2 );
    EXPECT_EQ((*rdata)[N*N/2],  NN2);
    EXPECT_EQ((*rdata)[N*N-1]  ,NN );
    
    std::valarray<uint8_t> diff = (*data) - (*rdata);
    EXPECT_EQ(diff.sum(), 0) << "Image data does not match expected values";

    rimg.reset();
    ff.Close();
    EXPECT_FALSE(ff.isOpen());
}

TEST(FITSimg, Create_SBYTE)
{
    verbose = verboseLevel::VERBOSE_NONE;

    size_t N = ((verbose&verboseLevel::VERBOSE_DEBUG)==verboseLevel::VERBOSE_DEBUG)?10:256;
    FITSimg<int8_t> img(2,{N,N});
    EXPECT_EQ(img.Size(1), N);
    EXPECT_EQ(img.Size(2), N);

    std::valarray<int8_t>* data = img.GetData<int8_t>();
    ASSERT_NE(data, nullptr);
    EXPECT_EQ(img.Nelements(),data->size());
    
    int8_t k = -128;
    int8_t N2=0,NN2=0,NN=0;
    for(size_t j=0; j<img.Size(2); j++)
    {
        for(size_t i=0; i<img.Size(1); i++)
        {
            (*data)[i+j*img.Size(1)] = static_cast<int8_t>(k);
            if(i+j*img.Size(1) == N/2) N2 = k;
            if(i+j*img.Size(1) == N*N/2) NN2 = k;
            if(i+j*img.Size(1) == N*N-1) NN = k;
        }
        k++;
    }

    EXPECT_EQ(img[N/2]    ,N2 );
    EXPECT_EQ(img[N*N/2]  ,NN2);
    EXPECT_EQ(img[N*N-1]  ,NN );

    img.Write("testdata/test_sbyte.fits", true);
    FITSmanager ff("testdata/test_sbyte.fits");
    EXPECT_TRUE(ff.isOpen());
    std::shared_ptr<FITScube> rimg = ff.GetPrimary();
    EXPECT_NE(rimg, nullptr);
    EXPECT_EQ(rimg->Size(1), 256);
    EXPECT_EQ(rimg->Size(2), 256);

    std::valarray<int8_t>* rdata = rimg->GetData<int8_t>();
    ASSERT_NE(rdata, nullptr);
    EXPECT_EQ(rimg->Nelements(),rdata->size());

    if((verbose & verboseLevel::VERBOSE_DEBUG) == verboseLevel::VERBOSE_DEBUG)
    {
        for(size_t i=0; i < rdata->size(); ++i) std::cout<<"["<<i<<"]"<<(*rdata)[i]<<"   ";
        std::cout<<std::endl;
    }

    EXPECT_EQ((*rdata)[N/2],    N2 );
    EXPECT_EQ((*rdata)[N*N/2],  NN2);
    EXPECT_EQ((*rdata)[N*N-1]  ,NN );
    
    std::valarray<int8_t> diff = (*data) - (*rdata);
    EXPECT_EQ(diff.sum(), 0) << "Image data does not match expected values";

    rimg.reset();
    ff.Close();
    EXPECT_FALSE(ff.isOpen());
}

TEST(FITSimg, Create_SHORT)
{
    verbose = verboseLevel::VERBOSE_NONE;

    size_t N = ((verbose&verboseLevel::VERBOSE_DEBUG)==verboseLevel::VERBOSE_DEBUG)?10:256;
    FITSimg<int16_t> img(2,{N,N});
    EXPECT_EQ(img.Size(1), N);
    EXPECT_EQ(img.Size(2), N);

    std::valarray<int16_t>* data = img.GetData<int16_t>();
    ASSERT_NE(data, nullptr);
    EXPECT_EQ(img.Nelements(),data->size());
    
    int16_t k = std::numeric_limits<int16_t>::min();
    int16_t N2=0,NN2=0,NN=0;
    for(size_t j=0; j<img.Size(2); j++)
        for(size_t i=0; i<img.Size(1); i++)
        {
            (*data)[i+j*img.Size(1)] = k;
            if(i+j*img.Size(1) == N/2) N2    = k;
            if(i+j*img.Size(1) == N*N/2) NN2 = k;
            if(i+j*img.Size(1) == N*N-1) NN  = k;

            k++;
        }

    EXPECT_EQ(img[N/2],    N2 );
    EXPECT_EQ(img[N*N/2],  NN2);
    EXPECT_EQ(img[N*N-1]  ,NN );

    img.Write("testdata/test_short.fits", true);
    FITSmanager ff("testdata/test_short.fits");
    EXPECT_TRUE(ff.isOpen());
    std::shared_ptr<FITScube> rimg = ff.GetPrimary();
    EXPECT_NE(rimg, nullptr);
    EXPECT_EQ(rimg->Size(1), N);
    EXPECT_EQ(rimg->Size(2), N);

    std::valarray<int16_t>* rdata = rimg->GetData<int16_t>();
    ASSERT_NE(rdata, nullptr);
    EXPECT_EQ(rimg->Nelements(),rdata->size());

    if((verbose & verboseLevel::VERBOSE_DEBUG) == verboseLevel::VERBOSE_DEBUG)
    {
        for(size_t i=0; i < rdata->size(); ++i) std::cout<<"["<<i<<"]"<<(*rdata)[i]<<"   ";
        std::cout<<std::endl;
    }

    EXPECT_EQ((*rdata)[N/2],    N2 );
    EXPECT_EQ((*rdata)[N*N/2],  NN2);
    EXPECT_EQ((*rdata)[N*N-1]  ,NN );
    
    std::valarray<int16_t> diff = (*data) - (*rdata);
    EXPECT_EQ(diff.sum(), 0) << "Image data does not match expected values";

    rimg.reset();
    ff.Close();
    EXPECT_FALSE(ff.isOpen());
}

TEST(FITSimg, Create_USHORT)
{
    verbose = verboseLevel::VERBOSE_NONE;

    size_t N = ((verbose&verboseLevel::VERBOSE_DEBUG)==verboseLevel::VERBOSE_DEBUG)?10:256;
    FITSimg<uint16_t> img(2,{N,N});
    EXPECT_EQ(img.Size(1), N);
    EXPECT_EQ(img.Size(2), N);
    EXPECT_EQ(img.HDU().GetUInt16ValueForKey("BZERO"),32768);
    EXPECT_EQ(img.HDU().GetUInt16ValueForKey("BSCALE"),1);
    EXPECT_EQ(img.ReadBzero(), 32768);
    EXPECT_EQ(img.ReadBscale(), 1);

    std::valarray<uint16_t>* data = img.GetData<uint16_t>();
    ASSERT_NE(data, nullptr);
    EXPECT_EQ(img.Nelements(),data->size());
    
    uint16_t k = 0;
    uint16_t N2=0,NN2=0,NN=0;
    uint16_t dN = static_cast<uint16_t>(static_cast<double>(std::numeric_limits<uint16_t>::max()) / static_cast<double>(N*N));
    if(dN < 1) dN = 1;
    for(size_t j=0; j<img.Size(2); j++)
        for(size_t i=0; i<img.Size(1); i++)
        {
            (*data)[i+j*img.Size(1)] = k;
            if(i+j*img.Size(1) == N/2) N2    = k;
            if(i+j*img.Size(1) == N*N/2) NN2 = k;
            if(i+j*img.Size(1) == N*N-1) NN  = k;

            k+=dN;

        }

    EXPECT_EQ(img[N/2],    N2 );
    EXPECT_EQ(img[N*N/2],  NN2);
    EXPECT_EQ(img[N*N-1]  ,NN );

    img.Write("testdata/test_ushort.fits", true);
    FITSmanager ff("testdata/test_ushort.fits");
    EXPECT_TRUE(ff.isOpen());
    std::shared_ptr<FITScube> rimg = ff.GetPrimary();
    EXPECT_NE(rimg, nullptr);
    EXPECT_EQ(rimg->Size(1), N);
    EXPECT_EQ(rimg->Size(2), N);

    std::valarray<uint16_t>* rdata = rimg->GetData<uint16_t>();
    ASSERT_NE(rdata, nullptr);
    EXPECT_EQ(rimg->Nelements(),rdata->size());

    if((verbose & verboseLevel::VERBOSE_DEBUG) == verboseLevel::VERBOSE_DEBUG)
    {
        for(size_t i=0; i < rdata->size(); ++i) std::cout<<"["<<i<<"]"<<(*rdata)[i]<<"   ";
        std::cout<<std::endl;
    }

    EXPECT_EQ((*rdata)[N/2],    N2 );
    EXPECT_EQ((*rdata)[N*N/2],  NN2);
    EXPECT_EQ((*rdata)[N*N-1]  ,NN );
    
    std::valarray<uint16_t> diff = (*data) - (*rdata);
    EXPECT_EQ(diff.sum(), 0) << "Image data does not match expected values";

    rimg.reset();
    ff.Close();
    EXPECT_FALSE(ff.isOpen());
}

TEST(FITSimg, Create_LONG)
{
    verbose = verboseLevel::VERBOSE_NONE;

    size_t N = ((verbose&verboseLevel::VERBOSE_DEBUG)==verboseLevel::VERBOSE_DEBUG)?10:256;
    FITSimg<int32_t> img(2,{N,N});
    EXPECT_EQ(img.Size(1), N);
    EXPECT_EQ(img.Size(2), N);

    std::valarray<int32_t>* data = img.GetData<int32_t>();
    ASSERT_NE(data, nullptr);
    EXPECT_EQ(img.Nelements(),data->size());
    
    int32_t k = (int32_t) -65535;
    int32_t N2=0,NN2=0,NN=0;
    int32_t dN = static_cast<int32_t>(2.*65535. / static_cast<double>(N*N));

    for(size_t j=0; j<img.Size(2); j++)
        for(size_t i=0; i<img.Size(1); i++)
        {
            (*data)[i+j*img.Size(1)] = k;
            if(i+j*img.Size(1) == N/2)   N2  = k;
            if(i+j*img.Size(1) == N*N/2) NN2 = k;
            if(i+j*img.Size(1) == N*N-1) NN  = k;
            k+=dN;
        }

    EXPECT_EQ(img[N/2]    , N2  );
    EXPECT_EQ(img[N*N/2]  , NN2 );
    EXPECT_EQ(img[N*N-1]  , NN  );

    img.Write("testdata/test_long.fits", true);
    FITSmanager ff("testdata/test_long.fits");
    EXPECT_TRUE(ff.isOpen());
    std::shared_ptr<FITScube> rimg = ff.GetPrimary();
    EXPECT_NE(rimg, nullptr);
    EXPECT_EQ(rimg->Size(1), N);
    EXPECT_EQ(rimg->Size(2), N);

    std::valarray<int32_t>* rdata = rimg->GetData<int32_t>();
    ASSERT_NE(rdata, nullptr);
    EXPECT_EQ(rimg->Nelements(),rdata->size());

    if((verbose & verboseLevel::VERBOSE_DEBUG) == verboseLevel::VERBOSE_DEBUG)
    {
        for(size_t i=0; i < rdata->size(); ++i) std::cout<<"["<<i<<"]"<<(*rdata)[i]<<"   ";
        std::cout<<std::endl;
    }

    EXPECT_EQ((*rdata)[N/2]    , N2  );
    EXPECT_EQ((*rdata)[N*N/2]  , NN2 );
    EXPECT_EQ((*rdata)[N*N-1]  , NN  );
    
    std::valarray<int32_t> diff = (*data) - (*rdata);
    EXPECT_EQ(diff.sum(), 0) << "Image data does not match expected values";

    rimg.reset();
    ff.Close();
    EXPECT_FALSE(ff.isOpen());
}

TEST(FITSimg, Create_ULONG)
{
    verbose = verboseLevel::VERBOSE_NONE;

    size_t N = ((verbose&verboseLevel::VERBOSE_DEBUG)==verboseLevel::VERBOSE_DEBUG)?10:256;
    FITSimg<uint32_t> img(2,{N,N});
    EXPECT_EQ(img.Size(1), N);
    EXPECT_EQ(img.Size(2), N);

    std::valarray<uint32_t>* data = img.GetData<uint32_t>();
    ASSERT_NE(data, nullptr);
    EXPECT_EQ(img.Nelements(),data->size());
    
    uint32_t k = 0;
    uint32_t N2=0,NN2=0,NN=0;
    uint32_t dN = static_cast<uint16_t>(static_cast<double>(std::numeric_limits<uint32_t>::max()) / static_cast<double>(N*N));
    if(dN < 1) dN = 1;

    for(size_t j=0; j<img.Size(2); j++)
        for(size_t i=0; i<img.Size(1); i++)
        {
            (*data)[i+j*img.Size(1)] = k;
            if(i+j*img.Size(1) == N/2)   N2  = k;
            if(i+j*img.Size(1) == N*N/2) NN2 = k;
            if(i+j*img.Size(1) == N*N-1) NN  = k;
            k+=dN;
        }

    EXPECT_EQ(img[N/2]    , N2  );
    EXPECT_EQ(img[N*N/2]  , NN2 );
    EXPECT_EQ(img[N*N-1]  , NN  );

    img.Write("testdata/test_ulong.fits", true);
    FITSmanager ff("testdata/test_ulong.fits");
    EXPECT_TRUE(ff.isOpen());
    std::shared_ptr<FITScube> rimg = ff.GetPrimary();
    EXPECT_NE(rimg, nullptr);
    EXPECT_EQ(rimg->Size(1), N);
    EXPECT_EQ(rimg->Size(2), N);

    std::valarray<uint32_t>* rdata = rimg->GetData<uint32_t>();
    ASSERT_NE(rdata, nullptr);
    EXPECT_EQ(rimg->Nelements(),rdata->size());

    if((verbose & verboseLevel::VERBOSE_DEBUG) == verboseLevel::VERBOSE_DEBUG)
    {
        for(size_t i=0; i < rdata->size(); ++i) std::cout<<"["<<i<<"]"<<(*rdata)[i]<<"   ";
        std::cout<<std::endl;
    }

    EXPECT_EQ((*rdata)[N/2]    , N2  );
    EXPECT_EQ((*rdata)[N*N/2]  , NN2 );
    EXPECT_EQ((*rdata)[N*N-1]  , NN  );
    
    std::valarray<uint32_t> diff = (*data) - (*rdata);
    EXPECT_EQ(diff.sum(), 0) << "Image data does not match expected values";

    rimg.reset();
    ff.Close();
    EXPECT_FALSE(ff.isOpen());
}

TEST(FITSimg, Create_LONGLONG)
{
    verbose = verboseLevel::VERBOSE_NONE;

    size_t N = ((verbose&verboseLevel::VERBOSE_DEBUG)==verboseLevel::VERBOSE_DEBUG)?10:256;
    FITSimg<int64_t> img(2,{N,N});
    EXPECT_EQ(img.Size(1), N);
    EXPECT_EQ(img.Size(2), N);

    std::valarray<int64_t>* data = img.GetData<int64_t>();
    ASSERT_NE(data, nullptr);
    EXPECT_EQ(img.Nelements(),data->size());
    
    int64_t k = (int64_t) -65535;
    int64_t N2=0,NN2=0,NN=0;
    int64_t dN = static_cast<int64_t>(2.*65535. / static_cast<double>(N*N));

    for(size_t j=0; j<img.Size(2); j++)
        for(size_t i=0; i<img.Size(1); i++)
        {
            (*data)[i+j*img.Size(1)] = k;
            if(i+j*img.Size(1) == N/2) N2 = k;
            if(i+j*img.Size(1) == N*N/2) NN2 = k;
            if(i+j*img.Size(1) == N*N-1) NN = k;
            k+=dN;
        }

    EXPECT_EQ(img[N/2],    N2 );
    EXPECT_EQ(img[N*N/2],  NN2);
    EXPECT_EQ(img[N*N-1]  ,NN );

    img.Write("testdata/test_longlong.fits", true);
    FITSmanager ff("testdata/test_longlong.fits");
    EXPECT_TRUE(ff.isOpen());
    std::shared_ptr<FITScube> rimg = ff.GetPrimary();
    EXPECT_NE(rimg, nullptr);
    EXPECT_EQ(rimg->Size(1), N);
    EXPECT_EQ(rimg->Size(2), N);

    std::valarray<int64_t>* rdata = rimg->GetData<int64_t>();
    ASSERT_NE(rdata, nullptr);
    EXPECT_EQ(rimg->Nelements(),rdata->size());

    if((verbose & verboseLevel::VERBOSE_DEBUG) == verboseLevel::VERBOSE_DEBUG)
    {
        for(size_t i=0; i < rdata->size(); ++i) std::cout<<"["<<i<<"]"<<(*rdata)[i]<<"   ";
        std::cout<<std::endl;
    }

    EXPECT_EQ((*rdata)[N/2],    N2 );
    EXPECT_EQ((*rdata)[N*N/2],  NN2);
    EXPECT_EQ((*rdata)[N*N-1]  ,NN );
    
    std::valarray<int64_t> diff = (*data) - (*rdata);
    EXPECT_EQ(diff.sum(), 0) << "Image data does not match expected values";

    rimg.reset();
    ff.Close();
    EXPECT_FALSE(ff.isOpen());
}

TEST(FITSimg, Create_ULONGLONG)
{
    verbose = verboseLevel::VERBOSE_NONE;

    size_t N = ((verbose&verboseLevel::VERBOSE_DEBUG)==verboseLevel::VERBOSE_DEBUG)?10:256;
    FITSimg<uint64_t> img(2,{N,N});
    EXPECT_EQ(img.Size(1), N);
    EXPECT_EQ(img.Size(2), N);

    std::valarray<uint64_t>* data = img.GetData<uint64_t>();
    ASSERT_NE(data, nullptr);
    EXPECT_EQ(img.Nelements(),data->size());
    
    uint64_t k = 0;
    uint64_t N2=0,NN2=0,NN=0;
    uint64_t dN = static_cast<uint16_t>(static_cast<double>(std::numeric_limits<uint64_t>::max()) / static_cast<double>(N*N));
    if(dN < 1) dN = 1;

    for(size_t j=0; j<img.Size(2); j++)
        for(size_t i=0; i<img.Size(1); i++)
        {
            (*data)[i+j*img.Size(1)] = k;
            if(i+j*img.Size(1) == N/2) N2 = k;
            if(i+j*img.Size(1) == N*N/2) NN2 = k;
            if(i+j*img.Size(1) == N*N-1) NN = k;
            k+=dN;
        }

    EXPECT_EQ(img[N/2],    N2 );
    EXPECT_EQ(img[N*N/2],  NN2);
    EXPECT_EQ(img[N*N-1]  ,NN );

    img.Write("testdata/test_ulonglong.fits", true);
    FITSmanager ff("testdata/test_ulonglong.fits");
    EXPECT_TRUE(ff.isOpen());
    std::shared_ptr<FITScube> rimg = ff.GetPrimary();
    EXPECT_NE(rimg, nullptr);
    EXPECT_EQ(rimg->Size(1), N);
    EXPECT_EQ(rimg->Size(2), N);

    std::valarray<uint64_t>* rdata = rimg->GetData<uint64_t>();
    ASSERT_NE(rdata, nullptr);
    EXPECT_EQ(rimg->Nelements(),rdata->size());

    if((verbose & verboseLevel::VERBOSE_DEBUG) == verboseLevel::VERBOSE_DEBUG)
    {
        for(size_t i=0; i < rdata->size(); ++i) std::cout<<"["<<i<<"]"<<(*rdata)[i]<<"   ";
        std::cout<<std::endl;
    }

    EXPECT_EQ((*rdata)[N/2],    N2 );
    EXPECT_EQ((*rdata)[N*N/2],  NN2);
    EXPECT_EQ((*rdata)[N*N-1]  ,NN );
    
    std::valarray<uint64_t> diff = (*data) - (*rdata);
    EXPECT_EQ(diff.sum(), 0) << "Image data does not match expected values";

    rimg.reset();
    ff.Close();
    EXPECT_FALSE(ff.isOpen());
}

TEST(FITSimg, Create_FLOAT)
{
    verbose = verboseLevel::VERBOSE_NONE;

    size_t N = ((verbose&verboseLevel::VERBOSE_DEBUG)==verboseLevel::VERBOSE_DEBUG)?10:256;
    FITSimg<float> img(2,{N,N});
    EXPECT_EQ(img.Size(1), N);
    EXPECT_EQ(img.Size(2), N);

    std::valarray<float>* data = img.GetData<float>();
    ASSERT_NE(data, nullptr);
    EXPECT_EQ(img.Nelements(),data->size());
    
    for(size_t j=0; j<img.Size(2); j++)
        for(size_t i=0; i<img.Size(1); i++)
            (*data)[i+j*img.Size(1)] = static_cast<float>(j+1);

    EXPECT_EQ(img[N/2],    (float) 1);
    EXPECT_EQ(img[N*N/2],  (float) 129);
    EXPECT_EQ(img[N*N-1]  ,(float) 256);

    img.Write("testdata/test_float.fits", true);
    FITSmanager ff("testdata/test_float.fits");

    EXPECT_TRUE(ff.isOpen());
    std::shared_ptr<FITScube> rimg = ff.GetPrimary();
    EXPECT_NE(rimg, nullptr);
    EXPECT_EQ(rimg->Size(1), N);
    EXPECT_EQ(rimg->Size(2), N);
    EXPECT_EQ(rimg->GetMean() > std::numeric_limits<double>::min(), true);

    std::valarray<float>* rdata = rimg->GetData<float>();
    ASSERT_NE(rdata, nullptr);
    EXPECT_EQ(rimg->Nelements(),rdata->size());

    if((verbose & verboseLevel::VERBOSE_DEBUG) == verboseLevel::VERBOSE_DEBUG)
    {
        for(size_t i=0; i < rdata->size(); ++i) std::cout<<"["<<i<<"]"<<(*rdata)[i]<<"   ";
        std::cout<<std::endl;
    }

    EXPECT_EQ((*rdata)[N/2],    (float) 1);
    EXPECT_EQ((*rdata)[N*N/2],  (float) 129);
    EXPECT_EQ((*rdata)[N*N-1]  ,(float) 256);
    
    std::valarray<float> diff = (*data) - (*rdata);
    EXPECT_EQ(diff.sum(), 0) << "Image data does not match expected values";

    rimg.reset();
    ff.Close();
    EXPECT_FALSE(ff.isOpen());
}

TEST(FITSimg, Create_DOUBLE)
{
    verbose = verboseLevel::VERBOSE_NONE;

    size_t N = ((verbose&verboseLevel::VERBOSE_DEBUG)==verboseLevel::VERBOSE_DEBUG)?10:256;
    FITSimg<double> img(2,{N,N});
    EXPECT_EQ(img.Size(1), N);
    EXPECT_EQ(img.Size(2), N);

    std::valarray<double>* data = img.GetData<double>();
    ASSERT_NE(data, nullptr);
    EXPECT_EQ(img.Nelements(),data->size());
    
    for(size_t j=0; j<img.Size(2); j++)
        for(size_t i=0; i<img.Size(1); i++)
            (*data)[i+j*img.Size(1)] = static_cast<double>(j+1);

    EXPECT_EQ(img[N/2],    (double) 1);
    EXPECT_EQ(img[N*N/2],  (double) 129);
    EXPECT_EQ(img[N*N-1]  ,(double) 256);

    img.Write("testdata/test_double.fits", true);
    FITSmanager ff("testdata/test_double.fits");
    EXPECT_TRUE(ff.isOpen());
    std::shared_ptr<FITScube> rimg = ff.GetPrimary();
    EXPECT_NE(rimg, nullptr);
    EXPECT_EQ(rimg->Size(1), N);
    EXPECT_EQ(rimg->Size(2), N);
    EXPECT_EQ(rimg->GetMean() > std::numeric_limits<double>::min(), true);

    std::valarray<double>* rdata = rimg->GetData<double>();
    ASSERT_NE(rdata, nullptr);
    EXPECT_EQ(rimg->Nelements(),rdata->size());

    if((verbose & verboseLevel::VERBOSE_DEBUG) == verboseLevel::VERBOSE_DEBUG)
    {
        for(size_t i=0; i < rdata->size(); ++i) std::cout<<"["<<i<<"]"<<(*rdata)[i]<<"   ";
        std::cout<<std::endl;
    }

    EXPECT_EQ((*rdata)[N/2],    (double) 1);
    EXPECT_EQ((*rdata)[N*N/2],  (double) 129);
    EXPECT_EQ((*rdata)[N*N-1]  ,(double) 256);
    
    std::valarray<double> diff = (*data) - (*rdata);
    EXPECT_EQ(diff.sum(), 0) << "Image data does not match expected values";

    rimg.reset();
    ff.Close();
    EXPECT_FALSE(ff.isOpen());
}

TEST(FITSimg, Create_SHORT2FLOAT)
{
    verbose = verboseLevel::VERBOSE_NONE;

    size_t N = ((verbose&verboseLevel::VERBOSE_DEBUG)==verboseLevel::VERBOSE_DEBUG)?10:256;
    FITSimg<float> img(2,{N,N});
    EXPECT_EQ(img.Size(1), N);
    EXPECT_EQ(img.Size(2), N);

    std::valarray<float>* data = img.GetData<float>();
    ASSERT_NE(data, nullptr);
    EXPECT_EQ(img.Nelements(),data->size());
    
    float k = -1250.;
    float N2=0,NN2=0,NN=0;
    float dN = (2*1260.)/static_cast<float>(N*N);
    for(size_t j=0; j<img.Size(2); j++)
        for(size_t i=0; i<img.Size(1); i++)
        {
            (*data)[i+j*img.Size(1)] = k;
            if(i+j*img.Size(1) == N/2) N2    = k;
            if(i+j*img.Size(1) == N*N/2) NN2 = k;
            if(i+j*img.Size(1) == N*N-1) NN  = k;

            k+=dN;
        }
    
    (*data) /= 1e4;
    N2/=1e4; NN2/=1e4; NN/=1e4;

    if((verbose & verboseLevel::VERBOSE_DEBUG) == verboseLevel::VERBOSE_DEBUG)
    {
        for(size_t i=0; i < data->size(); ++i) std::cout<<"["<<i<<"]"<<(*data)[i]<<"   ";
        std::cout<<std::endl;
    }

    EXPECT_NEAR(img[N/2],    N2 , 1e-4);
    EXPECT_NEAR(img[N*N/2],  NN2, 1e-4);
    EXPECT_NEAR(img[N*N-1]  ,NN , 1e-4);

    img.Bscale((double)1e-4);
    img.Bzero( (double)0.0);
    img.BitPerPixel(SHORT_IMG,FLOAT_IMG);
    
    img.Write("testdata/test_short2float.fits", true);
    FITSmanager ff("testdata/test_short2float.fits");

    EXPECT_TRUE(ff.isOpen());
    std::shared_ptr<FITScube> rimg = ff.GetPrimary();
    EXPECT_NE(rimg, nullptr);
    EXPECT_EQ(rimg->Size(1), N);
    EXPECT_EQ(rimg->Size(2), N);

    std::valarray<float>* rdata = rimg->GetData<float>();
    ASSERT_NE(rdata, nullptr);
    EXPECT_EQ(rimg->Nelements(),rdata->size());

    if((verbose & verboseLevel::VERBOSE_DEBUG) == verboseLevel::VERBOSE_DEBUG)
    {
        for(size_t i=0; i < rdata->size(); ++i) std::cout<<"["<<i<<"]"<<(*rdata)[i]<<"   ";
        std::cout<<std::endl;
    }

    EXPECT_NEAR((*rdata)[N/2],    N2 ,1e-4);
    EXPECT_NEAR((*rdata)[N*N/2],  NN2,1e-4);
    EXPECT_NEAR((*rdata)[N*N-1]  ,NN ,1e-4);
    
    std::valarray<float> diff = (*data) - (*rdata);
    EXPECT_NEAR(diff.sum(), 0,1e-4) << "Image data does not match expected values";

    rimg.reset();
    ff.Close();
    EXPECT_FALSE(ff.isOpen());
}

TEST(FITSimg, Create_LONG2DOUBLE)
{
    verbose = verboseLevel::VERBOSE_NONE;

    size_t N = ((verbose&verboseLevel::VERBOSE_DEBUG)==verboseLevel::VERBOSE_DEBUG)?10:256;
    FITSimg<double> img(2,{N,N});
    EXPECT_EQ(img.Size(1), N);
    EXPECT_EQ(img.Size(2), N);

    std::valarray<double>* data = img.GetData<double>();
    ASSERT_NE(data, nullptr);
    EXPECT_EQ(img.Nelements(),data->size());
    
    double k = -1250.;
    double N2=0,NN2=0,NN=0;
    double dN = (2*1260.)/static_cast<double>(N*N);
    for(size_t j=0; j<img.Size(2); j++)
        for(size_t i=0; i<img.Size(1); i++)
        {
            (*data)[i+j*img.Size(1)] = k;
            if(i+j*img.Size(1) == N/2) N2    = k;
            if(i+j*img.Size(1) == N*N/2) NN2 = k;
            if(i+j*img.Size(1) == N*N-1) NN  = k;

            k+=dN;
        }
    
    (*data) /= 1e4;
    N2/=1e4; NN2/=1e4; NN/=1e4;

    if((verbose & verboseLevel::VERBOSE_DEBUG) == verboseLevel::VERBOSE_DEBUG)
    {
        for(size_t i=0; i < data->size(); ++i) std::cout<<"["<<i<<"]"<<(*data)[i]<<"   ";
        std::cout<<std::endl;
    }

    EXPECT_NEAR(img[N/2],    N2 , 1e-4);
    EXPECT_NEAR(img[N*N/2],  NN2, 1e-4);
    EXPECT_NEAR(img[N*N-1]  ,NN , 1e-4);

    img.Bscale((double)1e-4);
    img.Bzero( (double)0.0);
    img.BitPerPixel(LONG_IMG,DOUBLE_IMG);
    
    img.Write("testdata/test_long2double.fits", true);
    FITSmanager ff("testdata/test_long2double.fits");
    EXPECT_TRUE(ff.isOpen());
    std::shared_ptr<FITScube> rimg = ff.GetPrimary();
    EXPECT_NE(rimg, nullptr);
    EXPECT_EQ(rimg->Size(1), N);
    EXPECT_EQ(rimg->Size(2), N);

    std::valarray<double>* rdata = rimg->GetData<double>();
    ASSERT_NE(rdata, nullptr);
    EXPECT_EQ(rimg->Nelements(),rdata->size());

    if((verbose & verboseLevel::VERBOSE_DEBUG) == verboseLevel::VERBOSE_DEBUG)
    {
        for(size_t i=0; i < rdata->size(); ++i) std::cout<<"["<<i<<"]"<<(*rdata)[i]<<"   ";
        std::cout<<std::endl;
    }

    EXPECT_NEAR((*rdata)[N/2],    N2 ,1e-4);
    EXPECT_NEAR((*rdata)[N*N/2],  NN2,1e-4);
    EXPECT_NEAR((*rdata)[N*N-1]  ,NN ,1e-4);
    
    std::valarray<double> diff = (*data) - (*rdata);
    EXPECT_NEAR(diff.sum(), 0,1e-3) << "Image data does not match expected values";

    rimg.reset();
    ff.Close();
    EXPECT_FALSE(ff.isOpen());
}

using StatTypes = ::testing::Types<uint8_t,int8_t,int16_t,uint16_t,int32_t,uint32_t,int64_t,uint64_t,float,double>;
TYPED_TEST_SUITE(FITSimgStatsTest, StatTypes);

TYPED_TEST(FITSimgStatsTest, arrayStatistics)
{
    verbose = verboseLevel::VERBOSE_NONE;
    using T = typename TestFixture::value_type;

    this->EnsureOutDir();

    const size_t N = TestFixture::N();
    FITSimg<T> img(2, {N, N});
    
    auto data = img.template GetData<T>();
    ASSERT_NE(data, nullptr);

    // fill predictable pattern: value = (i % 256) + (j)
    size_t k = 0;
    for (size_t j = 0; j < img.Size(2); ++j)
        for (size_t i = 0; i < img.Size(1); ++i)
        {
            if(k >= 100)
                img.MaskPixels({i + j * img.Size(1)});
            (*data)[i + j * img.Size(1)] = static_cast<T>(k);
            k++ ;
        }


    // compute expected stats
    std::valarray<bool> mask = img.GetMask();
    const double nelems = static_cast<double>(((std::valarray<bool>)mask[!mask]).size());
    
    EXPECT_NEAR(img.GetMinimum()      , (double)(0), 1e-6);
    EXPECT_NEAR(img.GetMaximum()      , (nelems-1.), 1e-12);
    EXPECT_NEAR(img.GetSum()          , (nelems * (nelems - 1.)) / 2.0, 1e-12);
    EXPECT_NEAR(img.GetMean()         , (nelems - 1.) / 2.0, 1e-12);
    EXPECT_NEAR(img.GetMedian()       , (nelems - 1.) / 2.0, 1e-12);
    EXPECT_NEAR(img.GetVariance()     , nelems * ( nelems +1 ) / 12.0, 1e-12);
    EXPECT_NEAR(img.GetStdDev()       , std::sqrt(nelems * ( nelems +1 ) / 12.0), 1e-12);
    EXPECT_NEAR(img.GetRMS()          , std::sqrt(((nelems - 1.) * (2 * nelems - 1)) / 6.0), 1e-12);
    EXPECT_NEAR(img.GetRMSE()         , std::sqrt(( nelems * nelems - 1. ) / 12.0), 1e-12);
    EXPECT_NEAR(img.Get5thpercentil() , (0.05 * (nelems - 1.)), 1e-12);
    EXPECT_NEAR(img.Get95thpercentil(), (0.95 * (nelems - 1.)), 1e-12);
    EXPECT_NEAR(img.Get25thpercentil(), (0.25 * (nelems - 1.)), 1e-12);
    EXPECT_NEAR(img.Get75thpercentil(), (0.75 * (nelems - 1.)), 1e-12);
    EXPECT_NEAR(img.GetQuadraticMean(), std::sqrt(((nelems - 1.) * (2 * nelems - 1)) / 6.0), 1e-5);
    EXPECT_NEAR(img.GetKurtosis()     , -6. * (nelems * nelems + 1.) / (5. * (nelems * nelems - 1.)), 5e-4);
    EXPECT_NEAR(img.GetSkewness()     , 0.0, 1e-5);
}

TEST(FITSimg, Read_SHORT)
{
    verbose = verboseLevel::VERBOSE_NONE;

    std::string src = "testdata/testkeys.fits";

    // Use the copied file for all operations

    FITSmanager ff(src);
    EXPECT_TRUE(ff.isOpen());

    std::shared_ptr<FITScube> img = ff.GetPrimary();
    EXPECT_NE(img, nullptr);
    EXPECT_EQ(img->Size(1), 300);
    EXPECT_EQ(img->Size(2), 300);

    size_t n = img->PixelIndex({150,150});
    EXPECT_EQ(n, 150 + 150*300);
    EXPECT_EQ(img->Int16ValueAtPixel({150,150}), 8801);
    EXPECT_EQ(img->Int16ValueAtPixel({0,0}), 3768);
    EXPECT_EQ(img->Int16ValueAtPixel({299,299}), 3965);
    EXPECT_EQ(img->Int16ValueAtPixel({59,290}), 6168);

    img.reset();
    ff.Close();
    EXPECT_FALSE(ff.isOpen());
}

TEST(FITSimg, Test_Crop)
{
    verbose = verboseLevel::VERBOSE_NONE;

    std::string src = "testdata/testkeys.fits";

    // Use the copied file for all operations

    FITSmanager ff(src);
    EXPECT_TRUE(ff.isOpen());

    std::shared_ptr<FITScube> img = ff.GetPrimary();
    EXPECT_NE(img, nullptr);
    EXPECT_EQ(img->Size(1), 300);
    EXPECT_EQ(img->Size(2), 300);

    
    std::shared_ptr<FITScube> cimg = img->Window(50,25,60,75);
    EXPECT_NE(cimg, nullptr);
    EXPECT_EQ(cimg->Size(1), 60);
    EXPECT_EQ(cimg->Size(2), 75);

    for(size_t j=0; j<cimg->Size(2); j++)
        for(size_t i=0; i<cimg->Size(1); i++)
        {
            EXPECT_EQ(cimg->Int16ValueAtPixel({i,j}), img->Int16ValueAtPixel({i+50,j+25}));
            EXPECT_EQ(cimg->getNumberOfWCS(), img->getNumberOfWCS());
            EXPECT_EQ(cimg->getNumberOfWCS(), 1);

            worldCoords wcsrc = img->WorldCoordinates(img->PixelIndex({i+50,j+25}), 0);
            worldCoords wcscr = cimg->WorldCoordinates(cimg->PixelIndex({i,j}), 0);


            EXPECT_NEAR(wcsrc[0], wcscr[0], 1e-6);
            EXPECT_NEAR(wcsrc[1], wcscr[1], 1e-6);
        }

    std::shared_ptr<FITScube> cpy_img = ff.GetPrimary();
    
    cpy_img->Resize(std::pair<size_t,size_t>(50,60), std::pair<size_t,size_t>(25,75));
    EXPECT_EQ(cpy_img->Size(1), 60);
    EXPECT_EQ(cpy_img->Size(2), 75);

    for(size_t j=0; j<cpy_img->Size(2); j++)
        for(size_t i=0; i<cpy_img->Size(1); i++)
        {
            EXPECT_EQ(cpy_img->Int16ValueAtPixel({i,j}), img->Int16ValueAtPixel({i+50,j+25}));
            EXPECT_EQ(cpy_img->getNumberOfWCS(), img->getNumberOfWCS());
            EXPECT_EQ(cpy_img->getNumberOfWCS(), 1);

            worldCoords wcsrc = img->WorldCoordinates(img->PixelIndex({i+50,j+25}), 0);
            worldCoords wcscr = cpy_img->WorldCoordinates(cpy_img->PixelIndex({i,j}), 0);


            EXPECT_NEAR(wcsrc[0], wcscr[0], 1e-6);
            EXPECT_NEAR(wcsrc[1], wcscr[1], 1e-6);
        }

    img.reset();
    cpy_img.reset();
    ff.Close();
    EXPECT_FALSE(ff.isOpen());
}

TEST(FITSimg, WorldAxesComeFromTheFitsWcs)
{
    verbose = verboseLevel::VERBOSE_NONE;

    FITSmanager ff("testdata/testkeys.fits");
    std::shared_ptr<FITScube> img = ff.GetPrimary();
    ASSERT_NE(img, nullptr);
    ASSERT_EQ(img->getNumberOfWCS(), 1);

    EXPECT_TRUE(img->HasWorldCoordinates());
    EXPECT_EQ(img->WorldAxisNames(), img->getWCS().CTYPE(0));
    EXPECT_EQ(img->WorldAxisUnits(), img->getWCS().CUNIT(0));
    EXPECT_EQ(img->WorldAxisNames().size(), img->GetDimension());
    EXPECT_TRUE(img->WorldAxisNames(1).empty());     // no such WCS
    EXPECT_TRUE(img->WorldAxisUnits(-1).empty());

    // Without WCS: WorldCoordinates() gives the pixel back
    FITSimg<float> plain(std::vector<size_t>({10, 10}));
    EXPECT_FALSE(plain.HasWorldCoordinates());
    EXPECT_TRUE(plain.WorldAxisNames().empty());
    EXPECT_TRUE(plain.WorldAxisUnits().empty());
}

TEST(FITSimg, Test_RebinningWCS)
{
    verbose = verboseLevel::VERBOSE_NONE;

    std::string src = "testdata/testkeys.fits";

    // Use the copied file for all operations

    FITSmanager ff(src);
    EXPECT_TRUE(ff.isOpen());

    std::shared_ptr<FITScube> img = ff.GetPrimary();
    EXPECT_NE(img, nullptr);
    //EXPECT_EQ(img->Size(1), 300);
    //EXPECT_EQ(img->Size(2), 300);

    std::shared_ptr<FITScube> cimg = img->Rebin({4,4}, false);
    EXPECT_NE(cimg, nullptr);
    EXPECT_EQ(cimg->Size(1), img->Size(1)/4);
    EXPECT_EQ(cimg->Size(2), img->Size(2)/4);

    for(size_t j=0; j<cimg->Size(2); j++)
        for(size_t i=0; i<cimg->Size(1); i++)
        {
            // Binned pixel i (0-based) is the average of source pixels 4i..4i+3: its centre
            // is source coordinate 4i+1.5, exactly.
            worldCoords wcsrc =  img->WorldCoordinates(pixelCoords({4.*static_cast<double>(i)+1.5, 4.*static_cast<double>(j)+1.5}), 0);
            worldCoords wcscr = cimg->WorldCoordinates(cimg->PixelIndex({i    ,    j}), 0);
            EXPECT_NEAR(wcsrc[0], wcscr[0], 1e-9);
            EXPECT_NEAR(wcsrc[1], wcscr[1], 1e-9);
        }

    

    img.reset();
    cimg.reset();
    ff.Close();
    EXPECT_FALSE(ff.isOpen());
}

TEST(FITSimg, Naming)
{
    verbose = verboseLevel::VERBOSE_NONE;

    std::string src = "testdata/testkeys.fits";

    // Use the copied file for all operations

    FITSmanager ff(src);
    EXPECT_TRUE(ff.isOpen());

    std::shared_ptr<FITScube> img = ff.GetPrimary();
    EXPECT_NE(img, nullptr);
    EXPECT_EQ(img->Size(1), 300);
    EXPECT_EQ(img->Size(2), 300);

    EXPECT_EQ(img->GetName(), "NO NAME");
    img->SetName("MyImage");

    EXPECT_EQ(img->GetName(), "MyImage");
    

    img.reset();
    ff.Close();
    EXPECT_FALSE(ff.isOpen());
}

TYPED_TEST(FITSimgStatsTest, arrayRebinning)
{
    verbose = verboseLevel::VERBOSE_NONE;
    using T = typename TestFixture::value_type;

    this->EnsureOutDir();

    const size_t N = TestFixture::N();
    FITSimg<T> img(2, {N, N});
    
    auto data = img.template GetData<T>();
    ASSERT_NE(data, nullptr);

    // fill predictable pattern: value = (i % 256) + (j)
    for (size_t j = 0; j < img.Size(2); ++j)
        for (size_t i = 0; i < img.Size(1); ++i)
        {
            (*data)[i + j * img.Size(1)] = static_cast<T>(1);
        }

    std::shared_ptr<FITScube> rimg = img.Rebin({3,3},false);
    EXPECT_NE(rimg, nullptr);
    EXPECT_EQ(rimg->Size(1), N/3);
    EXPECT_EQ(rimg->Size(2), N/3);
    auto rdata = rimg->GetData<T>();
    for(size_t j=0; j<rdata->size(); j++)
        EXPECT_NEAR((*rdata)[j], (T)9, 1e-6);

    std::shared_ptr<FITScube> mimg = img.Rebin({3,3},true);
    EXPECT_NE(mimg, nullptr);
    EXPECT_EQ(mimg->Size(1), N/3);
    EXPECT_EQ(mimg->Size(2), N/3);
    auto mdata = mimg->GetData<T>();
    for(size_t j=0; j<mdata->size(); j++)
        EXPECT_NEAR((*mdata)[j], (T)1, 1e-6);
}

TYPED_TEST(FITSimgStatsTest, LayerParent)
{
    verbose = verboseLevel::VERBOSE_NONE;
    using T = typename TestFixture::value_type;

    this->EnsureOutDir();

    const size_t N = TestFixture::N();
    FITSimg<T> img(2, {N, N});
    
    auto data = img.template GetData<T>();
    ASSERT_NE(data, nullptr);

    // fill predictable pattern: value = (i % 256) + (j)
    size_t k = 0;
    for (size_t j = 0; j < img.Size(2); ++j)
        for (size_t i = 0; i < img.Size(1); ++i)
        {
            (*data)[i + j * img.Size(1)] = static_cast<T>(1);
            k++ ;
        }

    img.HDU().ValueForKey("CRPIX1", (double) 20.0);
    img.HDU().ValueForKey("CRPIX2", (double) 30.0);
    img.HDU().ValueForKey("CRVAL1", (double) 0.0);
    img.HDU().ValueForKey("CRVAL2", (double) 0.0);
    img.HDU().ValueForKey("CDELT1", (double) 0.5);
    img.HDU().ValueForKey("CDELT2", (double) 0.5);
    img.HDU().ValueForKey("CRPIX1A", (double) 0.0);
    img.HDU().ValueForKey("CRPIX2A", (double) 0.0);
    img.HDU().ValueForKey("CRVAL1A", (double) 10.0);
    img.HDU().ValueForKey("CRVAL2A", (double) 10.0);
    img.HDU().ValueForKey("CDELT1A", (double) 1);
    img.HDU().ValueForKey("CDELT2A", (double) 1);

    EXPECT_NO_THROW(img.reLoadWCS());
    EXPECT_EQ(img.getNumberOfWCS(), 2);
    
    
    for(size_t k = 2; k < 5; k++)
    {
        std::shared_ptr<FITScube> layer(new FITSimg<T>(2, {N,N}));
        auto ldata = layer->GetData<T>();
        ASSERT_NE(ldata, nullptr);
        
        for(size_t j=0; j<layer->Size(2); j++)
            for(size_t i=0; i<layer->Size(1); i++)
                (*ldata)[i + j * layer->Size(1)] = static_cast<T>(k);

        img.AddLayer((*layer.get()));
        EXPECT_EQ(img.Size(), (k)*N*N);
        EXPECT_EQ(img.Size(3), (k));

        EXPECT_EQ(img.getNumberOfWCS(), 2);
        EXPECT_EQ(img.getWCS().getNumberOfAxis(0), 3);
        EXPECT_EQ(img.getWCS().getNumberOfAxis(1), 3);
        EXPECT_NEAR(img.getWCS().CRPIX(0,3),1,1e-7);   // FITS: layer 0 is pixel 1
        EXPECT_NEAR(img.getWCS().CRVAL(0,3),1,1e-7);
        EXPECT_NEAR(img.getWCS().CDELT(0,3),1,1e-7);
        
        for(size_t iz=0; iz<img.Size(3); iz++)
            for(size_t iy=0; iy<img.Size(2); iy++)
                for(size_t ix=0; ix<img.Size(1); ix++)
                        EXPECT_EQ(img[img.PixelIndex({ix,iy,iz})], static_cast<T>(iz+1));
    }

    for(size_t k=0; k < img.Size(3); k++)
    {
        std::shared_ptr<FITScube> layer = img.Layer(k);
        EXPECT_NE(layer, nullptr);
        EXPECT_EQ(layer->Size(1), N);
        EXPECT_EQ(layer->Size(2), N);

        EXPECT_EQ(img.getNumberOfWCS(), 2);
        EXPECT_EQ(img.getWCS().getNumberOfAxis(0), 3);
        EXPECT_EQ(img.getWCS().getNumberOfAxis(1), 3);

        auto ldata = layer->GetData<T>();
        EXPECT_NEAR(layer->getWCS().CRPIX(0,3),1.-static_cast<double>(k),1e-7);
        EXPECT_NEAR(layer->getWCS().CRVAL(0,3),1,1e-7);
        EXPECT_NEAR(layer->getWCS().CDELT(0,3),1,1e-7);

        EXPECT_ANY_THROW(layer->WorldCoordinates(std::vector<size_t>({0,0}),0));
        EXPECT_ANY_THROW(layer->WorldCoordinates(std::vector<size_t>({0,0}),1));

        EXPECT_NO_THROW(layer->WorldCoordinates(std::vector<size_t>({0,0,0}),0));
        EXPECT_NO_THROW(layer->WorldCoordinates(std::vector<size_t>({0,0,0}),1));

        EXPECT_NEAR(layer->WorldCoordinates(std::vector<size_t>({0,0,0}),0)[2], 1.0 + static_cast<double>(k), 1e-7);
        EXPECT_NEAR(layer->WorldCoordinates(std::vector<size_t>({0,0,0}),1)[2], 1.0 + static_cast<double>(k), 1e-7);

        for(size_t j=0; j<layer->Size(2); j++)
            for(size_t i=0; i<layer->Size(1); i++)
                EXPECT_EQ((*ldata)[layer->PixelIndex({i,j})], static_cast<T>(k+1));
    }

    EXPECT_ANY_THROW(img.Layer(img.Size(3)));

    FITSimg<T> img2(2, {N+5,N+5});
    auto idata = img2.template GetData<T>();
    ASSERT_NE(idata, nullptr);

    for(size_t k = 0; k < idata->size(); k++)
        (*idata)[k] = static_cast<T>(5);

    EXPECT_ANY_THROW(img.AddLayer(img2));

    FITSimg<T> img3(2, {N,N+5});
    EXPECT_ANY_THROW(img.AddLayer(img3));

    FITSimg<T> img4(2, {N+5,N});
    EXPECT_ANY_THROW(img.AddLayer(img4));

    FITSimg<T> cube(3, {N+5,N+5,2});
    auto cdata = cube.template GetData<T>();
    ASSERT_NE(cdata, nullptr);

    for(size_t k = 0; k < cdata->size(); k++)
        (*cdata)[k] = static_cast<T>(10);

    img2.AddLayer(cube);
    EXPECT_EQ(img2.Size(), (3)*(N+5)*(N+5));
    EXPECT_EQ(img2.Size(3), (3));

    for(k = 0; k < img2.Size(3); k++)
    {
        std::shared_ptr<FITScube> layer = img2.Layer(k);
        EXPECT_NE(layer, nullptr);
        EXPECT_EQ(layer->Size(1), N+5);
        EXPECT_EQ(layer->Size(2), N+5);

        auto ldata = layer->GetData<T>();

        for(size_t j=0; j<ldata->size(); j++)
            if(k < 1)
                EXPECT_EQ((*ldata)[j], static_cast<T>(5));
            else
                EXPECT_EQ((*ldata)[j], static_cast<T>(10));
    }
}

TYPED_TEST(FITSimgStatsTest, LayerChild)
{
    verbose = verboseLevel::VERBOSE_NONE;
    using T = typename TestFixture::value_type;

    this->EnsureOutDir();

    const size_t N = TestFixture::N();
    FITSimg<T> img(2, {N, N});
    
    auto data = img.template GetData<T>();
    ASSERT_NE(data, nullptr);

    // fill predictable pattern: value = (i % 256) + (j)
    size_t k = 0;
    for (size_t j = 0; j < img.Size(2); ++j)
        for (size_t i = 0; i < img.Size(1); ++i)
        {
            (*data)[i + j * img.Size(1)] = static_cast<T>(1);
            k++ ;
        }

    img.HDU().ValueForKey("CRPIX1", (double) 20.0);
    img.HDU().ValueForKey("CRPIX2", (double) 30.0);
    img.HDU().ValueForKey("CRVAL1", (double) 0.0);
    img.HDU().ValueForKey("CRVAL2", (double) 0.0);
    img.HDU().ValueForKey("CDELT1", (double) 0.5);
    img.HDU().ValueForKey("CDELT2", (double) 0.5);
    img.HDU().ValueForKey("CRPIX1A", (double) 0.0);
    img.HDU().ValueForKey("CRPIX2A", (double) 0.0);
    img.HDU().ValueForKey("CRVAL1A", (double) 10.0);
    img.HDU().ValueForKey("CRVAL2A", (double) 10.0);
    img.HDU().ValueForKey("CDELT1A", (double) 1);
    img.HDU().ValueForKey("CDELT2A", (double) 1);

    EXPECT_NO_THROW(img.reLoadWCS());
    EXPECT_EQ(img.getNumberOfWCS(), 2);
    
    
    for(size_t k = 2; k < 5; k++)
    {
        FITSimg<T> layer(2, {N,N});
        auto ldata = layer.template GetData<T>();
        ASSERT_NE(ldata, nullptr);
        
        for(size_t j=0; j<layer.Size(2); j++)
            for(size_t i=0; i<layer.Size(1); i++)
                (*ldata)[i + j * layer.Size(1)] = static_cast<T>(k);

        img.AddLayer(layer);
        EXPECT_EQ(img.Size(), (k)*N*N);
        EXPECT_EQ(img.Size(3), (k));

        EXPECT_EQ(img.getNumberOfWCS(), 2);
        EXPECT_EQ(img.getWCS().getNumberOfAxis(0), 3);
        EXPECT_EQ(img.getWCS().getNumberOfAxis(1), 3);
        EXPECT_NEAR(img.getWCS().CRPIX(0,3),1,1e-7);   // FITS: layer 0 is pixel 1
        EXPECT_NEAR(img.getWCS().CRVAL(0,3),1,1e-7);
        EXPECT_NEAR(img.getWCS().CDELT(0,3),1,1e-7);
        
        for(size_t iz=0; iz<img.Size(3); iz++)
            for(size_t iy=0; iy<img.Size(2); iy++)
                for(size_t ix=0; ix<img.Size(1); ix++)
                        EXPECT_EQ(img[img.PixelIndex({ix,iy,iz})], static_cast<T>(iz+1));
    }

    for(size_t k=0; k < img.Size(3); k++)
    {
        std::shared_ptr<FITScube> layer = img.Layer(k);
        EXPECT_NE(layer, nullptr);
        EXPECT_EQ(layer->Size(1), N);
        EXPECT_EQ(layer->Size(2), N);

        EXPECT_EQ(img.getNumberOfWCS(), 2);
        EXPECT_EQ(img.getWCS().getNumberOfAxis(0), 3);
        EXPECT_EQ(img.getWCS().getNumberOfAxis(1), 3);

        auto ldata = layer->GetData<T>();
        EXPECT_NEAR(layer->getWCS().CRPIX(0,3),1.-static_cast<double>(k),1e-7);
        EXPECT_NEAR(layer->getWCS().CRVAL(0,3),1,1e-7);
        EXPECT_NEAR(layer->getWCS().CDELT(0,3),1,1e-7);

        EXPECT_ANY_THROW(layer->WorldCoordinates(std::vector<size_t>({0,0}),0));
        EXPECT_ANY_THROW(layer->WorldCoordinates(std::vector<size_t>({0,0}),1));

        EXPECT_NO_THROW(layer->WorldCoordinates(std::vector<size_t>({0,0,0}),0));
        EXPECT_NO_THROW(layer->WorldCoordinates(std::vector<size_t>({0,0,0}),1));

        EXPECT_NEAR(layer->WorldCoordinates(std::vector<size_t>({0,0,0}),0)[2], 1.0 + static_cast<double>(k), 1e-7);
        EXPECT_NEAR(layer->WorldCoordinates(std::vector<size_t>({0,0,0}),1)[2], 1.0 + static_cast<double>(k), 1e-7);

        for(size_t j=0; j<layer->Size(2); j++)
            for(size_t i=0; i<layer->Size(1); i++)
                EXPECT_EQ((*ldata)[layer->PixelIndex({i,j})], static_cast<T>(k+1));
    }

    EXPECT_ANY_THROW(img.Layer(img.Size(3)));

    FITSimg<T> img2(2, {N+5,N+5});
    auto idata = img2.template GetData<T>();
    ASSERT_NE(idata, nullptr);

    for(size_t k = 0; k < idata->size(); k++)
        (*idata)[k] = static_cast<T>(5);

    EXPECT_ANY_THROW(img.AddLayer(img2));

    FITSimg<T> img3(2, {N,N+5});
    EXPECT_ANY_THROW(img.AddLayer(img3));

    FITSimg<T> img4(2, {N+5,N});
    EXPECT_ANY_THROW(img.AddLayer(img4));

    FITSimg<T> cube(3, {N+5,N+5,2});
    auto cdata = cube.template GetData<T>();
    ASSERT_NE(cdata, nullptr);

    for(size_t k = 0; k < cdata->size(); k++)
        (*cdata)[k] = static_cast<T>(10);

    img2.AddLayer(cube);
    EXPECT_EQ(img2.Size(), (3)*(N+5)*(N+5));
    EXPECT_EQ(img2.Size(3), (3));

    for(k = 0; k < img2.Size(3); k++)
    {
        std::shared_ptr<FITScube> layer = img2.Layer(k);
        EXPECT_NE(layer, nullptr);
        EXPECT_EQ(layer->Size(1), N+5);
        EXPECT_EQ(layer->Size(2), N+5);

        auto ldata = layer->GetData<T>();

        for(size_t j=0; j<ldata->size(); j++)
            if(k < 1)
                EXPECT_EQ((*ldata)[j], static_cast<T>(5));
            else
                EXPECT_EQ((*ldata)[j], static_cast<T>(10));
    }
}

template<typename A, typename B>
struct TwoTypes { using T = A; using D = B; };

template<typename Pair>
class FITSimgMixTest : public ::testing::Test
{
    protected:
        using value_type = typename Pair::T;
        using other_type = typename Pair::D;
        static size_t N() { return 10; }
        void EnsureOutDir() const { std::filesystem::create_directories("testdata"); }
};

// instantiate the pair list: here all T are paired with double as D (adjust if you want other D per T)
using MixTypes = ::testing::Types<
    TwoTypes<uint8_t,double>,
    TwoTypes<uint8_t,float>,
    TwoTypes<uint8_t,uint64_t>,
    TwoTypes<uint8_t,int64_t>,
    TwoTypes<uint8_t,uint32_t>,
    TwoTypes<uint8_t,int32_t>,
    TwoTypes<uint8_t,uint16_t>,
    TwoTypes<uint8_t,int16_t>,
    TwoTypes<uint8_t,uint8_t>,
    TwoTypes<uint8_t,int8_t>,
    TwoTypes<int8_t,double>,
    TwoTypes<int8_t,float>,
    TwoTypes<int8_t,uint64_t>,
    TwoTypes<int8_t,int64_t>,
    TwoTypes<int8_t,uint32_t>,
    TwoTypes<int8_t,int32_t>,
    TwoTypes<int8_t,uint16_t>,
    TwoTypes<int8_t,int16_t>,
    TwoTypes<int8_t,uint8_t>,
    TwoTypes<int8_t,int8_t>,
    TwoTypes<uint16_t,double>,
    TwoTypes<uint16_t,float>,
    TwoTypes<uint16_t,uint64_t>,
    TwoTypes<uint16_t,int64_t>,
    TwoTypes<uint16_t,uint32_t>,
    TwoTypes<uint16_t,int32_t>,
    TwoTypes<uint16_t,uint16_t>,
    TwoTypes<uint16_t,int16_t>,
    TwoTypes<uint16_t,uint8_t>,
    TwoTypes<uint16_t,int8_t>,
    TwoTypes<int16_t,double>,
    TwoTypes<int16_t,float>,
    TwoTypes<int16_t,uint64_t>,
    TwoTypes<int16_t,int64_t>,
    TwoTypes<int16_t,uint32_t>,
    TwoTypes<int16_t,int32_t>,
    TwoTypes<int16_t,uint16_t>,
    TwoTypes<int16_t,int16_t>,
    TwoTypes<int16_t,uint8_t>,
    TwoTypes<int16_t,int8_t>,
    TwoTypes<uint32_t,double>,
    TwoTypes<uint32_t,float>,
    TwoTypes<uint32_t,uint64_t>,
    TwoTypes<uint32_t,int64_t>,
    TwoTypes<uint32_t,uint32_t>,
    TwoTypes<uint32_t,int32_t>,
    TwoTypes<uint32_t,uint16_t>,
    TwoTypes<uint32_t,int16_t>,
    TwoTypes<uint32_t,uint8_t>,
    TwoTypes<uint32_t,int8_t>,
    TwoTypes<int32_t,double>,
    TwoTypes<int32_t,float>,
    TwoTypes<int32_t,uint64_t>,
    TwoTypes<int32_t,int64_t>,
    TwoTypes<int32_t,uint32_t>,
    TwoTypes<int32_t,int32_t>,
    TwoTypes<int32_t,uint16_t>,
    TwoTypes<int32_t,int16_t>,
    TwoTypes<int32_t,uint8_t>,
    TwoTypes<int32_t,int8_t>,
    TwoTypes<uint64_t,double>,
    TwoTypes<uint64_t,float>,
    TwoTypes<uint64_t,uint64_t>,
    TwoTypes<uint64_t,int64_t>,
    TwoTypes<uint64_t,uint32_t>,
    TwoTypes<uint64_t,int32_t>,
    TwoTypes<uint64_t,uint16_t>,
    TwoTypes<uint64_t,int16_t>,
    TwoTypes<uint64_t,uint8_t>,
    TwoTypes<uint64_t,int8_t>,
    TwoTypes<int64_t,double>,
    TwoTypes<int64_t,float>,
    TwoTypes<int64_t,uint64_t>,
    TwoTypes<int64_t,int64_t>,
    TwoTypes<int64_t,uint32_t>,
    TwoTypes<int64_t,int32_t>,
    TwoTypes<int64_t,uint16_t>,
    TwoTypes<int64_t,int16_t>,
    TwoTypes<int64_t,uint8_t>,
    TwoTypes<int64_t,int8_t>,
    TwoTypes<float,double>,
    TwoTypes<float,float>,
    TwoTypes<float,uint64_t>,
    TwoTypes<float,int64_t>,
    TwoTypes<float,uint32_t>,
    TwoTypes<float,int32_t>,
    TwoTypes<float,uint16_t>,
    TwoTypes<float,int16_t>,
    TwoTypes<float,uint8_t>,
    TwoTypes<float,int8_t>,
    TwoTypes<double,double>,
    TwoTypes<double,float>,
    TwoTypes<double,uint64_t>,
    TwoTypes<double,int64_t>,
    TwoTypes<double,uint32_t>,
    TwoTypes<double,int32_t>,
    TwoTypes<double,uint16_t>,
    TwoTypes<double,int16_t>,
    TwoTypes<double,uint8_t>,
    TwoTypes<double,int8_t>
>;
TYPED_TEST_SUITE(FITSimgMixTest, MixTypes);

TYPED_TEST(FITSimgMixTest, opperators_scalar)
{
    verbose = verboseLevel::VERBOSE_NONE;
    using T = typename TestFixture::value_type;
    using D = typename TestFixture::other_type;
    
    this->EnsureOutDir();
    const size_t N = TestFixture::N();
    FITSimg<T> img(2, {N, N});

    auto data = img.template GetData<T>();
    ASSERT_NE(data, nullptr);

    for(size_t k = 0; k < data->size(); k++)
        (*data)[k] = static_cast<T>(10);

    D val = 10;

    img += val;
    for(size_t k = 0; k < data->size(); k++)
        EXPECT_EQ((*data)[k], static_cast<T>(20));

    img -= val;
    for(size_t k = 0; k < data->size(); k++)
        EXPECT_EQ((*data)[k], static_cast<T>(10));

    img *= val;
    for(size_t k = 0; k < data->size(); k++)
        EXPECT_EQ((*data)[k], static_cast<T>(100));

    img /= val;
    for(size_t k = 0; k < data->size(); k++)
        EXPECT_EQ((*data)[k], static_cast<T>(10));
}

TYPED_TEST(FITSimgMixTest, opperators_array)
{
    verbose = verboseLevel::VERBOSE_NONE;
    using T = typename TestFixture::value_type;
    using D = typename TestFixture::other_type;
    
    this->EnsureOutDir();
    const size_t N = TestFixture::N();
    FITSimg<T> img(2, {N, N});

    auto data = img.template GetData<T>();
    ASSERT_NE(data, nullptr);

    for(size_t k = 0; k < data->size(); k++)
        (*data)[k] = static_cast<T>(10);

    typename std::valarray<D> val(data->size());
    val*=(D) 0;
    val+=(D) 10;

    img += val;
    for(size_t k = 0; k < data->size(); k++)
        EXPECT_EQ((*data)[k], static_cast<T>(20));

    img -= val;
    for(size_t k = 0; k < data->size(); k++)
        EXPECT_EQ((*data)[k], static_cast<T>(10));

    img *= val;
    for(size_t k = 0; k < data->size(); k++)
        EXPECT_EQ((*data)[k], static_cast<T>(100));

    img /= val;
    for(size_t k = 0; k < data->size(); k++)
        EXPECT_EQ((*data)[k], static_cast<T>(10));
}

TYPED_TEST(FITSimgMixTest, opperators_img)
{
    verbose = verboseLevel::VERBOSE_NONE;
    using T = typename TestFixture::value_type;
    using D = typename TestFixture::other_type;
    
    this->EnsureOutDir();
    const size_t N = TestFixture::N();
    FITSimg<T> img(2, {N, N});

    auto data = img.template GetData<T>();
    ASSERT_NE(data, nullptr);

    for(size_t k = 0; k < data->size(); k++)
    {
        (*data)[k] = static_cast<T>(10);
        if(!(k%5)) img.MaskPixels({k});
    }

    pxMask mask = pxMask(img.GetMask());
    

    FITSimg<D> dmg(2, {N, N});
    auto ddata = dmg.template GetData<D>();
    ASSERT_NE(ddata, nullptr);

    for(size_t k = 0; k < ddata->size(); k++)
    {
        (*ddata)[k] = static_cast<D>(10.0);
        if(!(k%2)) dmg.MaskPixels({k});
    }

    img += dmg;
    for(size_t k = 0; k < data->size(); k++)
    {
        EXPECT_EQ((*data)[k], img.Masked(k)?10:static_cast<T>(20));
        if(!(k%5))
            EXPECT_TRUE(img.Masked(k));
        else if(!(k%2))
            EXPECT_TRUE(img.Masked(k));
        else
        EXPECT_FALSE(img.Masked(k));
    }
    img.UnmaskPixels(img.GetMask()); // restore original mask
    img.MaskPixels(mask);

    img -= dmg;
    for(size_t k = 0; k < data->size(); k++)
    {
        EXPECT_EQ((*data)[k], img.Masked(k)?10:static_cast<T>(10));
        if(!(k%5))
            EXPECT_TRUE(img.Masked(k));
        else if(!(k%2))
            EXPECT_TRUE(img.Masked(k));
        else
        EXPECT_FALSE(img.Masked(k));
    }
    img.UnmaskPixels(img.GetMask()); // restore original mask
    img.MaskPixels(mask);

    img *= dmg;
    for(size_t k = 0; k < data->size(); k++)
    {
        EXPECT_EQ((*data)[k], img.Masked(k)?10:static_cast<T>(100));
        if(!(k%5))
            EXPECT_TRUE(img.Masked(k));
        else if(!(k%2))
            EXPECT_TRUE(img.Masked(k));
        else
        EXPECT_FALSE(img.Masked(k));
    }
    img.UnmaskPixels(img.GetMask()); // restore original mask
    img.MaskPixels(mask);

    img /= dmg;
    for(size_t k = 0; k < data->size(); k++)
    {
        EXPECT_EQ((*data)[k], img.Masked(k)?10:static_cast<T>(10));

        if(!(k%5))
            EXPECT_TRUE(img.Masked(k));
        else if(!(k%2))
            EXPECT_TRUE(img.Masked(k));
        else
        EXPECT_FALSE(img.Masked(k));
    }
    img.UnmaskPixels(img.GetMask()); // restore original mask
    img.MaskPixels(mask);
}


TYPED_TEST(FITSimgStatsTest, logical_scalar)
{
    verbose = verboseLevel::VERBOSE_NONE;
    using T = typename TestFixture::value_type;
    
    this->EnsureOutDir();
    const size_t N = TestFixture::N();
    T value = 10;
    FITSimg<T> img(2, {N, N});

    auto data = img.template GetData<T>();
    ASSERT_NE(data, nullptr);

    for(size_t k = 0; k < data->size(); k++)
    {
        (*data)[k] = static_cast<T>(value);
        if(!(k%5)) img.MaskPixels({k});
    }

    pxMask mask = pxMask(img.GetMask());
    
    std::vector<T> val({0,10,20});

    bool state = false;
    for(typename std::vector<T>::const_iterator it = val.begin(); it != val.end(); it++)
    {
        state = (value == *it);
        
        std::valarray<bool> res1 = (img == *it);
        EXPECT_TRUE(res1.size() == img.Nelements());
        for(size_t k = 0; k < res1.size(); k++)
        {
            if(!(k%5))
                EXPECT_FALSE(res1[k]);
            else
                EXPECT_EQ(res1[k],state);
        }

        state = (value != *it);
        res1 = (img != *it);
        EXPECT_TRUE(res1.size() == img.Nelements());
        for(size_t k = 0; k < res1.size(); k++)
        {
            if(!(k%5))
                EXPECT_FALSE(res1[k]);
            else
                EXPECT_EQ(res1[k],state);
        }

        state = (value >= *it);
        res1 = (img >= *it);
        EXPECT_TRUE(res1.size() == img.Nelements());
        for(size_t k = 0; k < res1.size(); k++)
        {
            if(!(k%5))
                EXPECT_FALSE(res1[k]);
            else
                EXPECT_EQ(res1[k],state);
        }

        state = (value > *it);
        res1 = (img > *it);
        EXPECT_TRUE(res1.size() == img.Nelements());
        for(size_t k = 0; k < res1.size(); k++)
        {
            if(!(k%5))
                EXPECT_FALSE(res1[k]);
            else
                EXPECT_EQ(res1[k],state);
        }

        state = (value <= *it);
        res1 = (img <= *it);
        EXPECT_TRUE(res1.size() == img.Nelements());
        for(size_t k = 0; k < res1.size(); k++)
        {
            if(!(k%5))
                EXPECT_FALSE(res1[k]);
            else
                EXPECT_EQ(res1[k],state);
        }

        state = (value < *it);
        res1 = (img < *it);
        EXPECT_TRUE(res1.size() == img.Nelements());
        for(size_t k = 0; k < res1.size(); k++)
        {
            if(!(k%5))
                EXPECT_FALSE(res1[k]);
            else
                EXPECT_EQ(res1[k],state);
        }

        state = (*it == value);
        res1 = (*it == img);
        EXPECT_TRUE(res1.size() == img.Nelements());
        for(size_t k = 0; k < res1.size(); k++)
        {
            if(!(k%5))
                EXPECT_FALSE(res1[k]);
            else
                EXPECT_EQ(res1[k],state);
        }

        state = (*it != value);
        res1 = (*it != img);
        EXPECT_TRUE(res1.size() == img.Nelements());
        for(size_t k = 0; k < res1.size(); k++)
        {
            if(!(k%5))
                EXPECT_FALSE(res1[k]);
            else
                EXPECT_EQ(res1[k],state);
        }

        state = (*it >= value);
        res1 = (*it >= img);
        EXPECT_TRUE(res1.size() == img.Nelements());
        for(size_t k = 0; k < res1.size(); k++)
        {
            if(!(k%5))
                EXPECT_FALSE(res1[k]);
            else
                EXPECT_EQ(res1[k],state);
        }

        state = (*it > value);
        res1 = (*it > img);
        EXPECT_TRUE(res1.size() == img.Nelements());
        for(size_t k = 0; k < res1.size(); k++)
        {
            if(!(k%5))
                EXPECT_FALSE(res1[k]);
            else
                EXPECT_EQ(res1[k],state);
        }

        state = (*it <= value);
        res1 = (*it <= img);
        EXPECT_TRUE(res1.size() == img.Nelements());
        for(size_t k = 0; k < res1.size(); k++)
        {
            if(!(k%5))
                EXPECT_FALSE(res1[k]);
            else
                EXPECT_EQ(res1[k],state);
        }

        state = (*it < value);
        res1 = (*it < img);
        EXPECT_TRUE(res1.size() == img.Nelements());
        for(size_t k = 0; k < res1.size(); k++)
        {
            if(!(k%5))
                EXPECT_FALSE(res1[k]);
            else
                EXPECT_EQ(res1[k],state);
        }
    }
}

TYPED_TEST(FITSimgStatsTest, logical_img)
{
    verbose = verboseLevel::VERBOSE_NONE;
    using T = typename TestFixture::value_type;
    
    this->EnsureOutDir();
    const size_t N = TestFixture::N();
    T value = 10;
    FITSimg<T> img(2, {N, N});

    auto data = img.template GetData<T>();
    ASSERT_NE(data, nullptr);

    for(size_t k = 0; k < data->size(); k++)
    {
        (*data)[k] = static_cast<T>(value);
        if(!(k%5)) img.MaskPixels({k});
    }

    pxMask mask = pxMask(img.GetMask());
    
    std::vector<T> val({0,10,20});

    bool state = false;
    for(typename std::vector<T>::const_iterator it = val.begin(); it != val.end(); it++)
    {
        FITSimg<T> cmp(2, {N, N});
        auto cdata = cmp.template GetData<T>();
        ASSERT_NE(cdata, nullptr);
        for(size_t k = 0; k < cdata->size(); k++)
        {
            (*cdata)[k] = static_cast<T>(*it);
            if(!(k%3)) cmp.MaskPixels({k});
        }
        
        state = (value == *it);
        std::valarray<bool> res1 = (img == cmp);
        EXPECT_TRUE(res1.size() == img.Nelements());
        for(size_t k = 0; k < res1.size(); k++)
        {
            if(!(k%5) || !(k%3))
                EXPECT_FALSE(res1[k]);
            else
                EXPECT_EQ(res1[k],state);
        }

        state = (value != *it);
        res1 = (img != cmp);
        EXPECT_TRUE(res1.size() == img.Nelements());
        for(size_t k = 0; k < res1.size(); k++)
        {
            if(!(k%5) || !(k%3))
                EXPECT_FALSE(res1[k]);
            else
                EXPECT_EQ(res1[k],state);
        }

        state = (value >= *it);
        res1 = (img >= cmp);
        EXPECT_TRUE(res1.size() == img.Nelements());
        for(size_t k = 0; k < res1.size(); k++)
        {
            if(!(k%5) || !(k%3))
                EXPECT_FALSE(res1[k]);
            else
                EXPECT_EQ(res1[k],state);
        }

        state = (value > *it);
        res1 = (img > cmp);
        EXPECT_TRUE(res1.size() == img.Nelements());
        for(size_t k = 0; k < res1.size(); k++)
        {
            if(!(k%5) || !(k%3))
                EXPECT_FALSE(res1[k]);
            else
                EXPECT_EQ(res1[k],state);
        }

        state = (value <= *it);
        res1 = (img <= cmp);
        EXPECT_TRUE(res1.size() == img.Nelements());
        for(size_t k = 0; k < res1.size(); k++)
        {
            if(!(k%5) || !(k%3))
                EXPECT_FALSE(res1[k]);
            else
                EXPECT_EQ(res1[k],state);
        }

        state = (value < *it);
        res1 = (img < cmp);
        EXPECT_TRUE(res1.size() == img.Nelements());
        for(size_t k = 0; k < res1.size(); k++)
        {
            if(!(k%5) || !(k%3))
                EXPECT_FALSE(res1[k]);
            else
                EXPECT_EQ(res1[k],state);
        }
    }
}

TYPED_TEST(FITSimgStatsTest, modifier)
{
    verbose = verboseLevel::VERBOSE_NONE;
    using T = typename TestFixture::value_type;
    
    this->EnsureOutDir();
    const size_t N = TestFixture::N();
    FITSimg<T> img(2, {N, N});

    auto data = img.template GetData<T>();
    ASSERT_NE(data, nullptr);
    for(size_t k = 0; k < data->size(); k++)
        (*data)[k] = static_cast<T>(0);

    std::shared_ptr<FITScube> imgptr(&img, [](FITScube*){/* no delete */});
    EXPECT_NE(imgptr, nullptr);
    EXPECT_EQ(imgptr->Size(1), N);
    EXPECT_EQ(imgptr->Size(2), N);
    EXPECT_EQ(imgptr->Nelements(), N*N);

    uint8_t u8 = 25;
    int8_t i8 = 5;
    int16_t i16 = 10;
    uint16_t u16 = 15;
    int32_t i32 = 20;
    uint32_t u32 = 25;
    int64_t i64 = 30;
    uint64_t u64 = 35;
    float f = 40.5;
    double d = 45.5;

    imgptr->SetPixelValue(u8,{2,0});  EXPECT_EQ( imgptr->PixelIndex({2,0}), 2 + 0*N);
    imgptr->SetPixelValue(i8,{3,5});  EXPECT_EQ( imgptr->PixelIndex({3,5}), 3 + 5*N);
    imgptr->SetPixelValue(i16,{4,7}); EXPECT_EQ( imgptr->PixelIndex({4,7}), 4 + 7*N);
    imgptr->SetPixelValue(u16,{5,9}); EXPECT_EQ( imgptr->PixelIndex({5,9}), 5 + 9*N);
    imgptr->SetPixelValue(i32,{6,11});EXPECT_EQ( imgptr->PixelIndex({6,11}), 6 + 11*N);
    imgptr->SetPixelValue(u32,{7,13});EXPECT_EQ( imgptr->PixelIndex({7,13}), 7 + 13*N);
    imgptr->SetPixelValue(i64,{8,15});EXPECT_EQ( imgptr->PixelIndex({8,15}), 8 + 15*N);
    imgptr->SetPixelValue(u64,{9,17});EXPECT_EQ( imgptr->PixelIndex({9,17}), 9 + 17*N);
    imgptr->SetPixelValue(f,{0,19});  EXPECT_EQ( imgptr->PixelIndex({0,19}), 0 + 19*N);
    imgptr->SetPixelValue(d,{8,10});  EXPECT_EQ( imgptr->PixelIndex({8,10}), 8 + 10*N);

    EXPECT_EQ( (*data)[2 + 0*N], static_cast<T>(u8));
    EXPECT_EQ( (*data)[3 + 5*N], static_cast<T>(i8));
    EXPECT_EQ( (*data)[4 + 7*N], static_cast<T>(i16));
    EXPECT_EQ( (*data)[5 + 9*N], static_cast<T>(u16));
    EXPECT_EQ( (*data)[6 + 11*N],static_cast<T>(i32));
    EXPECT_EQ( (*data)[7 + 13*N],static_cast<T>(u32));
    EXPECT_EQ( (*data)[8 + 15*N],static_cast<T>(i64));
    EXPECT_EQ( (*data)[9 + 17*N],static_cast<T>(u64));
    
    if constexpr (std::is_integral_v<T>)
    {
        EXPECT_EQ( (*data)[0 + 19*N],static_cast<T>(f+0.5));
        EXPECT_EQ( (*data)[8 + 10*N],static_cast<T>(d+0.5));
    }
    else
    {
        EXPECT_NEAR( (*data)[0 + 19*N],static_cast<T>(f), 1e-5);
        EXPECT_NEAR( (*data)[8 + 10*N],static_cast<T>(d), 1e-5);
    }

    EXPECT_EQ(imgptr->UByteValueAtPixel(2+0*N), static_cast<uint8_t>(u8));
    EXPECT_EQ(imgptr->UByteValueAtPixel({2,0}), imgptr->UByteValueAtPixel(2+0*N));
    EXPECT_EQ(imgptr->UInt8ValueAtPixel({2,0}), imgptr->UByteValueAtPixel(2+0*N));

    EXPECT_EQ(imgptr->ByteValueAtPixel(3+5*N), static_cast<int8_t>(i8));
    EXPECT_EQ(imgptr->ByteValueAtPixel({3,5}), imgptr->ByteValueAtPixel(3+5*N));
    EXPECT_EQ(imgptr->Int8ValueAtPixel({3,5}), imgptr->ByteValueAtPixel(3+5*N));

    EXPECT_EQ(imgptr->UShortValueAtPixel(5+9*N), static_cast<uint16_t>(u16));
    EXPECT_EQ(imgptr->UShortValueAtPixel({5,9}), imgptr->UShortValueAtPixel(5+9*N));
    EXPECT_EQ(imgptr->UInt16ValueAtPixel({5,9}), imgptr->UShortValueAtPixel(5+9*N));

    EXPECT_EQ(imgptr->ShortValueAtPixel(4+7*N), static_cast<int16_t>(i16));
    EXPECT_EQ(imgptr->ShortValueAtPixel({4,7}), imgptr->ShortValueAtPixel(4+7*N));
    EXPECT_EQ(imgptr->Int16ValueAtPixel({4,7}), imgptr->ShortValueAtPixel(4+7*N));

    EXPECT_EQ(imgptr->ULongValueAtPixel(7+13*N), static_cast<uint32_t>(u32));
    EXPECT_EQ(imgptr->ULongValueAtPixel({7,13}), imgptr->ULongValueAtPixel(7+13*N));
    EXPECT_EQ(imgptr->UInt32ValueAtPixel({7,13}), imgptr->ULongValueAtPixel(7+13*N));

    EXPECT_EQ(imgptr->LongValueAtPixel(6+11*N), static_cast<int32_t>(i32));
    EXPECT_EQ(imgptr->LongValueAtPixel({6,11}), imgptr->LongValueAtPixel(6+11*N));
    EXPECT_EQ(imgptr->Int32ValueAtPixel({6,11}), imgptr->LongValueAtPixel(6+11*N));

    EXPECT_EQ(imgptr->ULongLongValueAtPixel(9+17*N), static_cast<uint64_t>(u64));
    EXPECT_EQ(imgptr->ULongLongValueAtPixel({9,17}), imgptr->ULongLongValueAtPixel(9+17*N));
    EXPECT_EQ(imgptr->UInt64ValueAtPixel({9,17}), imgptr->ULongLongValueAtPixel(9+17*N));

    EXPECT_EQ(imgptr->LongLongValueAtPixel(8+15*N), static_cast<int64_t>(i64));
    EXPECT_EQ(imgptr->LongLongValueAtPixel({8,15}), imgptr->LongLongValueAtPixel(8+15*N));
    EXPECT_EQ(imgptr->Int64ValueAtPixel({8,15}), imgptr->LongLongValueAtPixel(8+15*N));

    if constexpr (std::is_integral_v<T>)
    {
        EXPECT_EQ(imgptr->FloatValueAtPixel(0+19*N), static_cast<float>(static_cast<int>(f+0.5)));
        EXPECT_EQ(imgptr->FloatValueAtPixel({0,19}), imgptr->FloatValueAtPixel(0+19*N));

        EXPECT_EQ(imgptr->DoubleValueAtPixel(8+10*N), static_cast<double>(static_cast<int>(d+0.5)));
        EXPECT_EQ(imgptr->DoubleValueAtPixel({8,10}), imgptr->DoubleValueAtPixel(8+10*N));
    }
    else
    {
        EXPECT_NEAR(imgptr->FloatValueAtPixel(0+19*N), f, 1e-5);
        EXPECT_NEAR(imgptr->FloatValueAtPixel({0,19}), f, 1e-5);

        EXPECT_NEAR(imgptr->DoubleValueAtPixel(8+10*N), d, 1e-5);
        EXPECT_NEAR(imgptr->DoubleValueAtPixel({8,10}), d, 1e-5);
    }
}

TEST(FITSimg, WorldCoordinates)
{
    verbose = verboseLevel::VERBOSE_NONE;

    std::string src = "testdata/testkeys.fits";

    // Use the copied file for all operations

    FITSmanager ff(src);
    EXPECT_TRUE(ff.isOpen());

    std::shared_ptr<FITScube> img = ff.GetPrimary();
    EXPECT_NE(img, nullptr);
    EXPECT_EQ(img->Size(1), 300);
    EXPECT_EQ(img->Size(2), 300);

    // test pixel to world and back
    size_t k = 0;
    for(size_t j=0; j< img->Size(2); j++)
    {
        for(size_t i=0; i< img->Size(1); i++)
        {
            EXPECT_EQ(k, img->PixelIndex({i,j}));
            EXPECT_EQ(i, img->PixelCoordinates(k)[0]);
            EXPECT_EQ(j, img->PixelCoordinates(k)[1]);
            worldCoords world0 = img->WorldCoordinates(k);

            worldCoords world1 = img->WorldCoordinates(std::vector<size_t>({i,j}));

            worldCoords world2 = img->WorldCoordinates(pixelCoords({static_cast<double>(i),static_cast<double>(j)}));
            EXPECT_NEAR(world0[0], world1[0], 5e-6);
            EXPECT_NEAR(world0[1], world1[1], 5e-6);
            EXPECT_NEAR(world0[0], world2[0], 5e-6);
            EXPECT_NEAR(world0[1], world2[1], 5e-6);

            pixelCoords pix = img->World2Pixel(world2);
            EXPECT_EQ(static_cast<size_t>(pix[0]+0.5), i);
            EXPECT_EQ(static_cast<size_t>(pix[1]+0.5), j);
            k++;
        }
    }
    
    EXPECT_NO_THROW(ff.Close());
    EXPECT_FALSE(ff.isOpen());
}

TEST(FITSimg, WorldCoordinatesMatrix)
{
    verbose = verboseLevel::VERBOSE_NONE;

    std::string src = "testdata/testkeys.fits";

    // Use the copied file for all operations

    FITSmanager ff(src);
    EXPECT_TRUE(ff.isOpen());

    std::shared_ptr<FITScube> img = ff.GetPrimary();
    EXPECT_NE(img, nullptr);
    EXPECT_EQ(img->Size(1), 300);
    EXPECT_EQ(img->Size(2), 300);

    std::valarray<size_t> piX(img->Nelements());
    for(size_t k=0; k< img->Nelements(); k++)
        piX[k] = k;

    worldVectors world = img->WorldCoordinatesVector(piX);
    std::valarray<size_t> piY = img->World2PixelArray(world);

    for(size_t k=0; k< img->Nelements(); k++)
        EXPECT_EQ(piX[k], piY[k]);


    EXPECT_NO_THROW(ff.Close());
    EXPECT_FALSE(ff.isOpen());
}

// Pins the pixel convention. The round trips above hold whatever the convention, which is
// how a one pixel offset between FITScube and wcslib went unnoticed: here FITScube (0-based,
// array) is compared with FITSwcs (1-based, FITS) directly.
TEST(FITSimg, WorldCoordinatesConvention)
{
    verbose = verboseLevel::VERBOSE_NONE;

    std::string src = "testdata/testkeys.fits";

    FITSmanager ff(src);
    EXPECT_TRUE(ff.isOpen());

    std::shared_ptr<FITScube> img = ff.GetPrimary();
    ASSERT_NE(img, nullptr);
    ASSERT_GT(img->getNumberOfWCS(), 0u);

    for(size_t j : {size_t(0), size_t(17), img->Size(2)-1})
        for(size_t i : {size_t(0), size_t(42), img->Size(1)-1})
        {
            // Array pixel (i,j) is FITS pixel (i+1,j+1).
            const worldCoords viaCube = img->WorldCoordinates(img->PixelIndex({i,j}));
            const worldCoords viaWcs  = img->getWCS().pixel2world(0, {pixelCoords({static_cast<double>(i)+1., static_cast<double>(j)+1.})})[0];
            EXPECT_NEAR(viaCube[0], viaWcs[0], 1e-10);
            EXPECT_NEAR(viaCube[1], viaWcs[1], 1e-10);

            // World2Pixel is the inverse, in array coordinates.
            const pixelCoords px = img->World2Pixel(viaWcs);
            EXPECT_NEAR(px[0], static_cast<double>(i), 1e-6);
            EXPECT_NEAR(px[1], static_cast<double>(j), 1e-6);
        }

    // Left of the first pixel's edge is outside the array, not a wrapped-around index.
    EXPECT_EQ(img->PixelIndex(pixelCoords({-0.6, 0.})), img->Nelements());
    EXPECT_EQ(img->PixelIndex(pixelCoords({-0.4, 0.})), size_t(0));

    EXPECT_NO_THROW(ff.Close());
    EXPECT_FALSE(ff.isOpen());
}

TEST(FITSimgCast, Cast_INT16_to_DOUBLE_and_back)
{
        verbose = verboseLevel::VERBOSE_NONE;

        const size_t W = 5, H = 5;
        FITSimg<int16_t> src(2, {W, H});
        auto sdata = src.GetData<int16_t>();
        ASSERT_NE(sdata, nullptr);
        ASSERT_EQ(src.Size(1), W);
        ASSERT_EQ(src.Size(2), H);
        ASSERT_EQ(src.Nelements(), W * H);

        // Fill values in allowed int16_t range
        // Pattern: value = i + j*W - 50 (kept small)
        for (size_t j = 0; j < H; ++j)
                for (size_t i = 0; i < W; ++i)
                        (*sdata)[i + j * W] = static_cast<int16_t>(int(i + j * W) - 50);

        // Set header keys to verify propagation
        src.HDU().ValueForKey("BSCALE", (double)1.0);
        src.HDU().ValueForKey("BZERO", (double)0.0);
        src.HDU().ValueForKey("CRPIX1", (double)2.0);
        src.HDU().ValueForKey("CRPIX2", (double)3.0);
        src.HDU().ValueForKey("OBJECT", std::string("CastTest"), fChar);
        src.HDU().ValueForKey("MYNUM", (double)42.0);

        // Cast to double
        std::shared_ptr<FITScube> dcast = src.cast<double>();
        ASSERT_NE(dcast, nullptr);
        EXPECT_EQ(dcast->Size(1), W);
        EXPECT_EQ(dcast->Size(2), H);

        auto ddata = dcast->GetData<double>();
        ASSERT_NE(ddata, nullptr);
        ASSERT_EQ(ddata->size(), sdata->size());

        // Header propagation checks
        // Custom and standard keys should be preserved
        EXPECT_DOUBLE_EQ(dcast->HDU().GetDoubleValueForKey("BSCALE"), 1.0);
        EXPECT_DOUBLE_EQ(dcast->HDU().GetDoubleValueForKey("BZERO"), 0.0);
        EXPECT_DOUBLE_EQ(dcast->HDU().GetDoubleValueForKey("CRPIX1"), 2.0);
        EXPECT_DOUBLE_EQ(dcast->HDU().GetDoubleValueForKey("CRPIX2"), 3.0);
        EXPECT_EQ(dcast->HDU().GetValueForKey("OBJECT"), std::string("CastTest"));
        EXPECT_DOUBLE_EQ(dcast->HDU().GetDoubleValueForKey("MYNUM"), 42.0);

        // Data value checks (promotion without scaling)
        for (size_t k = 0; k < ddata->size(); ++k)
                EXPECT_DOUBLE_EQ((*ddata)[k], static_cast<double>((*sdata)[k]));

        // Cast back to int16_t
        std::shared_ptr<FITScube> scast = dcast->cast<int16_t>();
        ASSERT_NE(scast, nullptr);
        EXPECT_EQ(scast->Size(1), W);
        EXPECT_EQ(scast->Size(2), H);

        auto s2data = scast->GetData<int16_t>();
        ASSERT_NE(s2data, nullptr);
        ASSERT_EQ(s2data->size(), sdata->size());

        // Header propagation checks (still preserved)
        EXPECT_DOUBLE_EQ(scast->HDU().GetDoubleValueForKey("BSCALE"), 1.0);
        EXPECT_DOUBLE_EQ(scast->HDU().GetDoubleValueForKey("BZERO"), 0.0);
        EXPECT_DOUBLE_EQ(scast->HDU().GetDoubleValueForKey("CRPIX1"), 2.0);
        EXPECT_DOUBLE_EQ(scast->HDU().GetDoubleValueForKey("CRPIX2"), 3.0);
        EXPECT_EQ(scast->HDU().GetValueForKey("OBJECT"), std::string("CastTest"));
        EXPECT_DOUBLE_EQ(scast->HDU().GetDoubleValueForKey("MYNUM"), 42.0);

        // Data equality after round-trip
        for (size_t k = 0; k < s2data->size(); ++k)
                EXPECT_EQ((*s2data)[k], (*sdata)[k]);
}

TEST(FITSimgCast, Cast_UINT32_to_UINT16_clamping)
{
        verbose = verboseLevel::VERBOSE_NONE;

        const size_t W = 5, H = 5;
        FITSimg<uint32_t> src(2, {W, H});
        auto sdata = src.GetData<uint32_t>();
        ASSERT_NE(sdata, nullptr);

        // Fill with values including overflows for uint16_t
        // Sequence in first 10 cells then repeat:
        // 0, 65535, 70000, 1000000, 42, 12345, 65534, 999999999, 1, 65536, ...
        const uint32_t seq[] = {
                0u, 65535u, 70000u, 1000000u, 42u,
                12345u, 65534u, 999999999u, 1u, 65536u
        };
        const size_t S = sizeof(seq)/sizeof(seq[0]);
        for (size_t k = 0; k < src.Nelements(); ++k)
                (*sdata)[k] = seq[k % S];

        // Set header keys to verify propagation
        src.HDU().ValueForKey("BSCALE", (double)1.0);
        src.HDU().ValueForKey("BZERO", (double)0.0);
        src.HDU().ValueForKey("MYNUM", (double)7.0);

        // Cast to uint16_t
        std::shared_ptr<FITScube> ccast = src.cast<uint16_t>();
        ASSERT_NE(ccast, nullptr);
        EXPECT_EQ(ccast->Size(1), W);
        EXPECT_EQ(ccast->Size(2), H);

        auto cdata = ccast->GetData<uint16_t>();
        ASSERT_NE(cdata, nullptr);
        ASSERT_EQ(cdata->size(), sdata->size());

        // Header propagation checks
        EXPECT_DOUBLE_EQ(ccast->HDU().GetDoubleValueForKey("BSCALE"), 1.0);
        EXPECT_DOUBLE_EQ(ccast->HDU().GetDoubleValueForKey("BZERO"), 32768);
        EXPECT_DOUBLE_EQ(ccast->HDU().GetDoubleValueForKey("MYNUM"), 7.0);

        // Clamping checks
        const uint16_t U16_MAX = std::numeric_limits<uint16_t>::max();
        const uint16_t U16_MIN = std::numeric_limits<uint16_t>::min();

        for (size_t k = 0; k < cdata->size(); ++k)
        {
                const uint32_t v = (*sdata)[k];
                uint16_t expected;
                if (v > U16_MAX)
                {
                    expected = U16_MAX;
                    EXPECT_TRUE(ccast->Masked(k)); // should be masked due to overflow
                }
                else
                    expected = static_cast<uint16_t>(v);
                EXPECT_EQ((*cdata)[k], expected);
                 
                // ensure no negative case since uint32_t input (kept for completeness)
                EXPECT_GE((*cdata)[k], U16_MIN);
                EXPECT_LE((*cdata)[k], U16_MAX);
        }
}

// ---------------------------------------------------------------------------
//  Arithmetic operators (+=, -=, *=, /=): masks, rounding, zero divisors,
//  multi-threaded path
// ---------------------------------------------------------------------------

namespace
{
    // Sets both process-wide parallel thresholds (scalar and array operands) and restores them
    // when the scope ends.
    struct ParallelThresholdGuard
    {
        size_t savedScalar = FITScube::ScalarParallelThreshold();
        size_t savedArray  = FITScube::ArrayParallelThreshold();
        explicit ParallelThresholdGuard(size_t value)
        {
            FITScube::SetScalarParallelThreshold(value);
            FITScube::SetArrayParallelThreshold(value);
        }
        ~ParallelThresholdGuard()
        {
            FITScube::SetScalarParallelThreshold(savedScalar);
            FITScube::SetArrayParallelThreshold(savedArray);
        }
    };

    // Number of pixels whose value or mask differs between a and b.
    template<typename T>
    size_t countDifferences(const FITSimg<T>& a, const FITSimg<T>& b)
    {
        const std::valarray<T>* da = a.template GetData<T>();
        const std::valarray<T>* db = b.template GetData<T>();
        size_t nDiff = 0;
        for(size_t k = 0; k < da->size(); ++k)
            if((*da)[k] != (*db)[k] || a.Masked(k) != b.Masked(k))
                ++nDiff;
        return nDiff;
    }
}

TEST(FITSimgOperators, MaskedPixelsUnchanged)
{
    verbose = verboseLevel::VERBOSE_NONE;

    const size_t N = 10;
    FITSimg<float> img(2, {N, N});
    std::valarray<float>* data = img.GetData<float>();
    ASSERT_NE(data, nullptr);

    for(size_t k = 0; k < data->size(); ++k)
    {
        (*data)[k] = 10.f;
        if(!(k % 3)) img.MaskPixels({k});
    }

    const std::valarray<double> arr(2.0, data->size());

    img += 5.0;  img -= 1.0;  img *= 3.0;  img /= 2.0;   // scalar operands
    img += arr;  img -= arr;  img *= arr;  img /= arr;   // valarray operands

    for(size_t k = 0; k < data->size(); ++k)
    {
        if(!(k % 3))
        {
            EXPECT_TRUE(img.Masked(k));
            EXPECT_EQ((*data)[k], 10.f);
        }
        else
        {
            EXPECT_FALSE(img.Masked(k));
            EXPECT_FLOAT_EQ((*data)[k], 21.f);   // (10+5-1)*3/2 = 21, then +2-2, *2/2
        }
    }
}

TEST(FITSimgOperators, FloatOperandRoundsToNearest)
{
    verbose = verboseLevel::VERBOSE_NONE;

    const size_t N = 4;
    FITSimg<int16_t> img(2, {N, N});
    std::valarray<int16_t>* data = img.GetData<int16_t>();
    ASSERT_NE(data, nullptr);
    (*data) = static_cast<int16_t>(10);

    img -= 2.7;                                   // 10 - 3
    for(size_t k = 0; k < data->size(); ++k)
        EXPECT_EQ((*data)[k], 7);

    img += -2.7;                                  // 7 + (-3), not 7 + (-2)
    for(size_t k = 0; k < data->size(); ++k)
        EXPECT_EQ((*data)[k], 4);

    img += 2.5;                                   // halves away from zero: 4 + 3
    for(size_t k = 0; k < data->size(); ++k)
        EXPECT_EQ((*data)[k], 7);

    // valarray and image operands follow the same rule as the scalar one
    const std::valarray<double> arr(-2.7, data->size());
    img += arr;                                   // 7 + (-3)
    for(size_t k = 0; k < data->size(); ++k)
        EXPECT_EQ((*data)[k], 4);

    FITSimg<float> other(2, {N, N});
    std::valarray<float>* odata = other.GetData<float>();
    ASSERT_NE(odata, nullptr);
    (*odata) = 2.7f;
    img -= other;                                 // 4 - 3
    for(size_t k = 0; k < data->size(); ++k)
    {
        EXPECT_EQ((*data)[k], 1);
        EXPECT_FALSE(img.Masked(k));
    }
}

TEST(FITSimgOperators, DivisionByZeroIsMaskedOrThrows)
{
    verbose = verboseLevel::VERBOSE_NONE;

    const size_t N = 4;
    FITSimg<int16_t> img(2, {N, N});
    std::valarray<int16_t>* data = img.GetData<int16_t>();
    ASSERT_NE(data, nullptr);
    (*data) = static_cast<int16_t>(100);

    // scalar: 0.4 converts to 0 for an integer image
    EXPECT_THROW(img /= 0.4, FITSexception);
    EXPECT_THROW(img /= 0,   FITSexception);
    for(size_t k = 0; k < data->size(); ++k)
    {
        EXPECT_EQ((*data)[k], 100);
        EXPECT_FALSE(img.Masked(k));
    }

    // valarray: a divisor of 0, or 0.3 (converts to 0), masks the pixel and leaves it unchanged
    std::valarray<double> arr(4.0, data->size());
    arr[1] = 0.0;
    arr[2] = 0.3;
    img /= arr;
    for(size_t k = 0; k < data->size(); ++k)
    {
        if(k == 1 || k == 2)
        {
            EXPECT_TRUE(img.Masked(k));
            EXPECT_EQ((*data)[k], 100);
        }
        else
        {
            EXPECT_FALSE(img.Masked(k));
            EXPECT_EQ((*data)[k], 25);
        }
    }

    // image: same rule, added to the divisor image's own mask
    FITSimg<float> other(2, {N, N});
    std::valarray<float>* odata = other.GetData<float>();
    ASSERT_NE(odata, nullptr);
    (*odata)    = 5.f;
    (*odata)[3] = 0.f;
    (*odata)[4] = 0.3f;
    other.MaskPixels({5});
    img /= other;
    for(size_t k = 0; k < data->size(); ++k)
    {
        if(k == 1 || k == 2)
        {
            EXPECT_TRUE(img.Masked(k));
            EXPECT_EQ((*data)[k], 100);
        }
        else if(k >= 3 && k <= 5)
        {
            EXPECT_TRUE(img.Masked(k));
            EXPECT_EQ((*data)[k], 25);
        }
        else
        {
            EXPECT_FALSE(img.Masked(k));
            EXPECT_EQ((*data)[k], 5);
        }
    }
}

TEST(FITSimgOperators, UInt8WrapAround)
{
    verbose = verboseLevel::VERBOSE_NONE;

    FITSimg<uint8_t> img(2, {4, 4});
    std::valarray<uint8_t>* data = img.GetData<uint8_t>();
    ASSERT_NE(data, nullptr);
    (*data) = static_cast<uint8_t>(250);

    img += 10;                                    // (250 + 10) mod 256
    for(size_t k = 0; k < data->size(); ++k)
        EXPECT_EQ((*data)[k], 4);
}

TEST(FITSimgOperators, IntegerOverflowWrapsWithoutUndefinedBehaviour)
{
    verbose = verboseLevel::VERBOSE_NONE;

    // uint16 × uint16 is promoted to int in C++: 65535 × 65535 would overflow it.
    // (2^16 - 1)^2 = 2^32 - 2^17 + 1 ≡ 1 (mod 2^16), for scalar, valarray and image operands.
    {
        FITSimg<uint16_t> img(2, {4, 4});
        std::valarray<uint16_t>* data = img.GetData<uint16_t>();
        ASSERT_NE(data, nullptr);

        (*data) = static_cast<uint16_t>(65535);
        img *= static_cast<uint16_t>(65535);
        for(size_t k = 0; k < data->size(); ++k)
            EXPECT_EQ((*data)[k], 1);

        (*data) = static_cast<uint16_t>(65535);
        img *= std::valarray<uint16_t>(static_cast<uint16_t>(65535), data->size());
        for(size_t k = 0; k < data->size(); ++k)
            EXPECT_EQ((*data)[k], 1);

        FITSimg<uint16_t> other(2, {4, 4});
        (*other.GetData<uint16_t>()) = static_cast<uint16_t>(65535);
        (*data) = static_cast<uint16_t>(65535);
        img *= other;
        for(size_t k = 0; k < data->size(); ++k)
            EXPECT_EQ((*data)[k], 1);
    }

    // signed int32 overflow wraps as two's complement
    {
        const int32_t i32max = std::numeric_limits<int32_t>::max();
        const int32_t i32min = std::numeric_limits<int32_t>::min();

        FITSimg<int32_t> img(2, {4, 4});
        std::valarray<int32_t>* data = img.GetData<int32_t>();
        ASSERT_NE(data, nullptr);

        (*data) = i32max;
        img += 1;
        for(size_t k = 0; k < data->size(); ++k)
            EXPECT_EQ((*data)[k], i32min);

        img -= 1;
        for(size_t k = 0; k < data->size(); ++k)
            EXPECT_EQ((*data)[k], i32max);

        img *= 2;                                 // 2^32 - 2 ≡ -2
        for(size_t k = 0; k < data->size(); ++k)
            EXPECT_EQ((*data)[k], -2);

        // MIN / -1 overflows int32: it wraps to MIN, for scalar, valarray and image divisors
        (*data) = i32min;
        img /= -1;
        for(size_t k = 0; k < data->size(); ++k)
            EXPECT_EQ((*data)[k], i32min);

        img /= std::valarray<int32_t>(-1, data->size());
        for(size_t k = 0; k < data->size(); ++k)
            EXPECT_EQ((*data)[k], i32min);

        FITSimg<int32_t> minusOne(2, {4, 4});
        (*minusOne.GetData<int32_t>()) = -1;
        img /= minusOne;
        for(size_t k = 0; k < data->size(); ++k)
        {
            EXPECT_EQ((*data)[k], i32min);
            EXPECT_FALSE(img.Masked(k));
        }

        // ordinary division by -1 is unchanged
        (*data) = 7;
        img /= -1;
        for(size_t k = 0; k < data->size(); ++k)
            EXPECT_EQ((*data)[k], -7);
    }

    // signed int16 results keep the low 16 bits
    {
        FITSimg<int16_t> img(2, {4, 4});
        std::valarray<int16_t>* data = img.GetData<int16_t>();
        ASSERT_NE(data, nullptr);

        (*data) = static_cast<int16_t>(32767);
        img += 1;
        for(size_t k = 0; k < data->size(); ++k)
            EXPECT_EQ((*data)[k], -32768);
    }
}

TEST(FITSimgOperators, ThreadedPathMatchesSingleThread)
{
    verbose = verboseLevel::VERBOSE_NONE;

    const size_t W = 1100, H = 1000;              // 1.1 M pixels: uneven chunk boundaries
    const size_t never = std::numeric_limits<size_t>::max();

    // image to modify: values in [-300, 700), every 7th pixel masked
    auto fillImage = [&](FITSimg<int32_t>& img)
    {
        std::valarray<int32_t>* d = img.GetData<int32_t>();
        pxMask m(false, d->size());
        for(size_t k = 0; k < d->size(); ++k)
        {
            (*d)[k] = static_cast<int32_t>(k % 1000) - 300;
            m[k]    = !(k % 7);
        }
        img.MaskPixels(m);
    };

    FITSimg<int32_t> serial(2, {W, H}), threaded(2, {W, H});
    fillImage(serial);
    fillImage(threaded);

    // operands: valarray of 1.6 (→ 2), image of (k % 5) * 0.7 (→ 0, 1, 1, 2, 3) with every 11th pixel masked
    const std::valarray<double> arr(1.6, W * H);
    FITSimg<float> other(2, {W, H});
    {
        std::valarray<float>* od = other.GetData<float>();
        pxMask m(false, od->size());
        for(size_t k = 0; k < od->size(); ++k)
        {
            (*od)[k] = static_cast<float>(k % 5) * 0.7f;
            m[k]     = !(k % 11);
        }
        other.MaskPixels(m);
    }

    auto step = [&](const char* what, auto&& op)
    {
        { ParallelThresholdGuard g(never); op(serial);   }
        { ParallelThresholdGuard g(0);     op(threaded); }
        EXPECT_EQ(countDifferences(serial, threaded), 0u) << "after " << what;
    };

    step("+= scalar",   [&](FITSimg<int32_t>& im){ im += 7.6;   });
    EXPECT_EQ((*threaded.GetData<int32_t>())[1], -299 + 8);   // the threaded pass did run
    step("-= scalar",   [&](FITSimg<int32_t>& im){ im -= 3;     });
    step("*= scalar",   [&](FITSimg<int32_t>& im){ im *= 2;     });
    step("/= scalar",   [&](FITSimg<int32_t>& im){ im /= 1.6;   });
    step("+= valarray", [&](FITSimg<int32_t>& im){ im += arr;   });
    step("-= valarray", [&](FITSimg<int32_t>& im){ im -= arr;   });
    step("*= valarray", [&](FITSimg<int32_t>& im){ im *= arr;   });
    step("/= valarray", [&](FITSimg<int32_t>& im){ im /= arr;   });
    step("+= image",    [&](FITSimg<int32_t>& im){ im += other; });
    step("-= image",    [&](FITSimg<int32_t>& im){ im -= other; });
    step("*= image",    [&](FITSimg<int32_t>& im){ im *= other; });
    step("/= image",    [&](FITSimg<int32_t>& im){ im /= other; });
}

// ---------------------------------------------------------------------------
//  Timing sweep used to choose FITScube::kDefaultScalarParallelThreshold ("+= scalar" rows)
//  and FITScube::kDefaultArrayParallelThreshold ("*= image" and "/= image" rows).
//  Disabled, so ctest skips it. Run it with:
//    ./gTest_FitsImage --gtest_also_run_disabled_tests --gtest_filter='FITSimgBench.*'
//  Each op is repeated on the same image, so images of a few MB stay in the CPU caches
//  between repetitions, which favours the single thread: images read from disk gain from
//  threads at somewhat smaller sizes than the suggestions printed at the end.
// ---------------------------------------------------------------------------

namespace
{
    // Median wall time (µs) of 7 calls of op on an image of n pixels, at the given threshold.
    template<typename T>
    double medianMicroseconds(size_t n, size_t threshold,
                              const std::function<void(FITSimg<T>&, const FITSimg<T>&)>& op)
    {
        FITSimg<T> img  (2, {size_t(1024), n / 1024});
        FITSimg<T> other(2, {size_t(1024), n / 1024});
        (*img.template GetData<T>())   = static_cast<T>(3);   // also touches every page before timing
        (*other.template GetData<T>()) = static_cast<T>(1);

        ParallelThresholdGuard guard(threshold);
        std::vector<double> t;
        for(int r = 0; r < 7; ++r)
        {
            const auto t0 = std::chrono::steady_clock::now();
            op(img, other);
            const auto t1 = std::chrono::steady_clock::now();
            t.push_back(std::chrono::duration<double, std::micro>(t1 - t0).count());
        }
        std::nth_element(t.begin(), t.begin() + 3, t.end());
        return t[3];
    }
}

TEST(FITSimgBench, DISABLED_parallelThresholdSweep)
{
    verbose = verboseLevel::VERBOSE_NONE;

    const size_t never = std::numeric_limits<size_t>::max();

    // per 2^k: largest parallel/serial time ratio over all types, for each operand kind
    std::map<int, double> worstScalar, worstArray;

    auto sweep = [&](const char* typeName, auto tag)
    {
        using T  = decltype(tag);
        using Op = std::function<void(FITSimg<T>&, const FITSimg<T>&)>;
        struct BenchOp { const char* name; bool scalar; Op op; };
        const std::vector<BenchOp> ops = {
            {"+= scalar", true,  [](FITSimg<T>& a, const FITSimg<T>&  ){ a += static_cast<T>(1); }},
            {"*= image",  false, [](FITSimg<T>& a, const FITSimg<T>& b){ a *= b; }},
            {"/= image",  false, [](FITSimg<T>& a, const FITSimg<T>& b){ a /= b; }},
        };

        for(int k = 14; k <= 24; ++k)
        {
            const size_t n = size_t(1) << k;
            for(const auto& op : ops)
            {
                const double ts = medianMicroseconds<T>(n, never, op.op);
                const double tp = medianMicroseconds<T>(n, 0,     op.op);
                const double r  = tp / ts;
                std::map<int, double>& worst = op.scalar ? worstScalar : worstArray;
                worst[k] = std::max(worst[k], r);
                std::printf("%-9s %-10s 2^%-3d %10zu %12.1f %12.1f %8.2f\n",
                            typeName, op.name, k, n, ts, tp, r);
            }
        }
    };

    std::printf("hardware_concurrency = %u\n", std::thread::hardware_concurrency());
    std::printf("%-9s %-10s %-5s %10s %12s %12s %8s\n",
                "type", "op", "n", "pixels", "serial us", "parallel us", "ratio");
    sweep("uint16_t", uint16_t{});
    sweep("float",    float{});
    sweep("double",   double{});

    // smallest 2^k from which parallel is at least 10 % faster for every type, at every larger size too
    auto crossover = [](const std::map<int, double>& worst)
    {
        int k0 = -1;
        for(auto it = worst.rbegin(); it != worst.rend(); ++it)
        {
            if(it->second > 0.9)
                break;
            k0 = it->first;
        }
        return k0;
    };

    auto report = [](const char* name, int k0)
    {
        if(k0 < 0)
            std::printf("%s: threads are not 10 %% faster at 2^24 pixels for every type: "
                        "set it above 2^24\n", name);
        else
            std::printf("Suggested FITScube::%s = size_t(1) << %d  (%zu pixels)\n",
                        name, k0, size_t(1) << k0);
    };

    std::printf("\n");
    report("kDefaultScalarParallelThreshold", crossover(worstScalar));
    report("kDefaultArrayParallelThreshold",  crossover(worstArray));
    SUCCEED();
}
