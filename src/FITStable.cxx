//
//  FITStable.cxx
//  DeepSkyLib
//
//  Created by GILLARD William
//  Centre de Physic des Particules de Marseille
//  Licensed under PolyForm Noncommercial 1.0.0
//  You may use, share and adapt this code for noncommercial purposes.
//  Commercial use requires a separate licence from the author.
//  Licence text: https://polyformproject.org/licenses/noncommercial/1.0.0/


#include <string>       // std::string
#include <iostream>     // std::cout
#include <sstream>      // std::stringstrea
#include <iomanip>      // std::setw
#include <stdexcept>
#include <algorithm>    // std::transform
#include <cctype>       // std::isspace, std::tolower
#include <cmath>        // std::isfinite
#include <locale>       // std::locale::classic
#include <numeric>      // std::iota
#include <type_traits>
#include <typeindex>
#include <vector>


#include <limits>
#if __cplusplus < 201103L
#include <memory>
#endif

#include <DSTfits/FITStable.h>
#include <DSTfits/FITSexception.h>
#include <DSTfits/FITSdata.h>
#include <DSTfits/FITSnumeric.h>

namespace DSL
{
    /** @brief Global mutex to serialize CFITSIO calls across threads. */
    std::recursive_timed_mutex g_cfitsio_mutex;
    
#pragma region - FITSform class implementation

#pragma region -- ctor/dtor

    /**
     * @brief Construct a column description with default scale/zero and scalar payload.
     * @param p 1-based column position in the FITS table.
     * @param name Column name (TTYPEn).
     * @param t FITS data type (dtype).
     * @param unit Optional unit string (TUNITn).
     */
    FITSform::FITSform(const size_t& p,const std::string& name, const dtype& t, const std::string unit):fname(name),ftype(t),fFixedWidth(false),funit(unit),fscale(1),fzero(0),frepeat(1),fwidth(1),fpos(p)
    {initWithType();}

    /**
     * @brief Construct a column description with explicit BSCALE/BZERO for scalar payload.
     * @param p 1-based column position.
     * @param name Column name.
     * @param t FITS data type.
     * @param s BSCALE-like scale factor to report.
     * @param z BZERO-like zero point to report.
     * @param unit Optional unit.
     */
    FITSform::FITSform(const size_t& p, const std::string& name, const dtype& t, const double& s, const double& z, const std::string unit):fname(name),ftype(t),fFixedWidth(false),funit(unit),fscale(s),fzero(z),frepeat(1),fwidth(1),fpos(p)
    {initWithType();}

    /**
     * @brief Construct a repeated (vector) column description with default scale/zero.
     * @param p 1-based column position.
     * @param name Column name.
     * @param t FITS data type.
     * @param r Repetition count (TFORMn repeat).
     * @param w Element width in bytes (for strings: char width).
     * @param unit Optional unit.
     */
    FITSform::FITSform(const size_t& p,const std::string& name, const dtype& t, const int64_t& r, const int64_t& w, const std::string unit):fname(name),ftype(t),fFixedWidth(false),funit(unit),fscale(1),fzero(0),frepeat(r),fwidth(w),fpos(p)
    {initWithType();}

    /**
     * @brief Construct a repeated (vector) column with explicit BSCALE/BZERO.
     * @param p 1-based column position.
     * @param name Column name.
     * @param t FITS data type.
     * @param r Repeat count (TFORMn).
     * @param w Width in bytes (or char width for strings).
     * @param s Scale factor.
     * @param z Zero point.
     * @param unit Optional unit.
     */
    FITSform::FITSform(const size_t& p, const std::string& name, const dtype& t, const int64_t& r, const int64_t& w, const double& s, const double& z, const std::string unit):fname(name),ftype(t),fFixedWidth(false),funit(unit),fscale(s),fzero(z),frepeat(r),fwidth(w),fpos(p)
    {initWithType();}


    FITSform::FITSform(const FITSform& col):fname(col.fname),ftype(col.ftype),fFixedWidth(col.fFixedWidth),funit(col.funit),fscale(col.fscale),fzero(col.fzero),frepeat(col.frepeat),fwidth(col.fwidth),fpos(col.fpos)
    {};
    
#pragma endregion

#pragma region -- static member function

    /**
     * @brief Get textual name for a FITS dtype.
     * @param tt Data type enumeration.
     * @return Upper-case string name (e.g. "SHORT", "DOUBLE", "STRING").
     */
    const std::string FITSform::getDataType(const dtype & tt)
    {
        std::string ss = std::string();
        
        switch(tt)
        {
            case tsbyte:
                ss += "SBYTE";
                break;
                
            case tshort:
                ss += "SHORT";
                break;
                
            case tushort:
                ss += "USHORT";
                break;
                
            case tint:
                ss += "INT";
                break;
                
            case tuint:
                ss += "UINT";
                break;
                
            case tlong:
                ss += "LONG";
                break;
                
            case tlonglong:
                ss += "LONGLONG";
                break;
                
            case tulong:
                ss += "ULONG";
                break;
                
            case tfloat:
                ss += "FLOAT";
                break;
                
            case tdouble:
                ss += "DOUBLE";
                break;
                
            case tstring:
                ss += "STRING";
                break;
                
            case tlogical:
                ss += "BOOL";
                break;
                
            case tbit:
                ss += "BIT";
                break;
                
            case tbyte:
                ss += "BYTE";
                break;
                
            case tcplx:
                ss += "COMPLEX";
                break;
                
            case tdbcplx:
                ss += "DOUBLE COMPLEX";
                break;
                
            default:
                ss += "UNKNOWN";
        }
        
        return ss;
    }
    
    /**
     * @brief Build a TFORM-compatible code string for this column.
     * @details
     *  Also sets implicit BSCALE/BZERO for unsigned pseudo-types when needed
     *  so that CFITSIO can represent them in signed storage.
     * @return The TFORMn payload (e.g. "1J", "16A", "2E", "C", ...).
     */
    const std::string FITSform::getTTYPE() const
    {
        std::string ss = std::string();
        ss += std::to_string(getNelem());
        
        switch(ftype)
        {
            case tsbyte:
                ss += "S";
                fzero=-128;
                fscale=1.0;
                break;
                
            case tshort:
                ss += "I";
                break;
                
            case tushort:
                ss += "U";
                fzero=32768;
                fscale=1.0;
                break;

            case tlong:
            case tint:
                ss += "J";
                break;
            
            case tulong:
            case tuint:
                ss += "V";
                fzero=2147483648;
                fscale=1.0;
                break;
                
            case tlonglong:
                ss += "K";
                break;
            
            case tulonglong:
                ss += "W";
                fzero = static_cast<double>(1ULL << 63);
                fscale=1.0;
                break;
                
            case tfloat:
                ss += "E";
                break;
                
            case tdouble:
                ss += "D";
                break;
                
            case tstring:
                ss.clear();
                if(getNelem() == 1)
                {
                    ss += std::to_string(getWidth());
                    ss += "A";
                }
                else
                {
                    ss += std::to_string(getNelem()*getWidth());
                    ss += "A";
                    ss += std::to_string(getWidth());
                }
                break;
                
            case tlogical:
                ss += "L";
                break;
                
            case tbit:
                ss += "X";
                break;
                
            case tbyte:
                ss += "B";
                break;
                
            case tcplx:
                ss += "C";
                break;
                
            case tdbcplx:
                ss += "M";
                break;
                
            default:
                ss += "I";
        }
        
        return ss;
    }
    
    /**
     * @brief Convert an input string (case-insensitive) into a dtype id.
     * @param stype Data type name (e.g., "short", "uint", "double complex").
     * @return Matching dtype or tnone if unrecognized.
     */
    const dtype FITSform::getDataTypeID(const std::string & stype)
    {
        dtype tt = tnone;
        
        std::string ss = std::string(stype);
        std::transform(ss.begin(), ss.end(), ss.begin(), ::tolower);
        
        if(!ss.compare("sbyte"))
            tt =tsbyte;
        else if(!ss.compare("short"))
            tt =tshort;
        else if(!ss.compare("ushort"))
            tt =tushort;
        else if(!ss.compare("int"))
            tt =tint;
        else if(!ss.compare("uint"))
            tt =tuint;
        else if(!ss.compare("long"))
            tt =tlong;
        else if(!ss.compare("longlong"))
            tt =tlonglong;
        else if(!ss.compare("ulong"))
            tt =tulong;
        else if(!ss.compare("float"))
            tt =tfloat;
        else if(!ss.compare("double"))
            tt =tdouble;
        else if(!ss.compare("string"))
            tt =tstring;
        else if(!ss.compare("bool"))
            tt =tlogical;
        else if(!ss.compare("bit"))
            tt =tbit;
        else if(!ss.compare("byte"))
            tt =tbyte;
        else if(!ss.compare("complex"))
            tt =tcplx;
        else if(!ss.compare("double complex"))
            tt = tdbcplx;
        else
            tt = tnone;
    
        return tt;
    }
 
    
#pragma endregion

#pragma region -- modifier
    /**
     * @brief Pretty-print this column's descriptor to an output stream.
     * @param out Output stream to print on.
     */
    void FITSform::Dump( std::ostream& out) const
    {
        out<<"\033[32m   |- COL #\033[0m "<<fpos<<std::endl
           <<"\033[32m   |   |- NAME  : \033[0m"<<fname<<std::endl
           <<"\033[32m   |   |- UNIT  : \033[0m"<<funit<<std::endl
           <<"\033[32m   |   |- TYPE  : \033[0m"<<getDataType(ftype)<<std::endl;
        
        if(frepeat > 1)
            out<<"\033[32m   |   |- NELEM : \033[0m"<<frepeat<<std::endl;
        if(fwidth > 0)
            out<<"\033[32m   |   |- WIDTH : \033[0m"<<fwidth<<" bytes/elmts"<<std::endl;
        
        out<<"\033[32m   |   |- SCALE : \033[0m"<<fscale<<std::endl
           <<"\033[32m   |   `- ZERO  : \033[0m"<<fzero<<std::endl;
        
        return;
    }
    
    
#pragma endregion
#pragma endregion

#pragma region - FITStable class implementation

#pragma region -- template specialization

    /**
     * @brief Read complex<float> (TFORM 'C') column values from CFITSIO table.
     * @param data Destination FITScolumn of pairs<float,float>.
     * @param fptr Shared pointer to an opened fitsfile.
     * @param row 1-based index of the first row to read.
     * @throws FITSexception on CFITSIO error.
     */
    template< >
    void FITStable::read(FITScolumn<FITSform::complex>* data,  const std::shared_ptr<fitsfile>& _fptr_,  const size_t& row)
    {
        std::shared_ptr<fitsfile> fptr;   
        {
            CFITSIOGuard  guard;
            fptr=_fptr_;
        }

        long nrows = 0; 
        int tbl_status = 0;
        fits_get_num_rows(fptr.get(), &nrows, &tbl_status);
        if(tbl_status)
            throw FITSexception(tbl_status,"FITStable","read<FITSform::complex>");

        nrows_cache = static_cast<size_t>(nrows);
        

        int64_t nelem = (static_cast<int64_t>(nrows)-(row-1))*2;
        
        float   *array  = new float [nelem];
        char *nullarray = new char  [nelem];
        int   anynull   = 0;

        
        if(ffgcf(fptr.get(), static_cast<int>(data->getType()), static_cast<int>(data->getPosition()), row, 1, nelem/2, array, nullarray, &anynull, &tbl_status))
        {
            delete [] array;
            nullarray = NULL;
            
            throw FITSexception(tbl_status,"FITStable","read<T>");
        }
        
        for(size_t k = 0; k < static_cast<size_t>(nelem); k+=2)
        {
            if(nullarray[k] && anynull)
                data->push_back(FITSform::complex(std::numeric_limits<float>::quiet_NaN() ,std::numeric_limits<float>::quiet_NaN()));
            else
                data->push_back(FITSform::complex(array[k],array[k+1]));
                
        }
        
        delete [] array;
        nullarray = NULL;
        
        return;
        
    }
    
    /**
     * @brief Read complex<double> (TFORM 'M') column values from CFITSIO table.
     * @param data Destination FITScolumn of pairs<double,double>.
     * @param fptr Shared pointer to an opened fitsfile.
     * @param row 1-based first row.
     * @throws FITSexception on CFITSIO error.
     */
    template< >
    void FITStable::read(FITScolumn<FITSform::dblcomplex>* data,  const std::shared_ptr<fitsfile>& _fptr_, const size_t& row)
    {
        std::shared_ptr<fitsfile> fptr;
        {
            CFITSIOGuard  guard;
            fptr=_fptr_;
        }

        long nrows = 0; 
        int tbl_status = 0;
        fits_get_num_rows(fptr.get(), &nrows, &tbl_status);
        if(tbl_status)
            throw FITSexception(tbl_status,"FITStable","read<FITSform::complex>");

        nrows_cache = static_cast<size_t>(nrows);

        int64_t nelem = (static_cast<int64_t>(nrows)-(row-1))*2;
        
        double   *array = new double [nelem];
        char *nullarray = new char   [nelem];
        int   anynull   = 0;
        
        if(ffgcf(fptr.get(), static_cast<int>(data->getType()), static_cast<int>(data->getPosition()), row, 1, nelem/2, array, nullarray, &anynull, &tbl_status))
        {
            delete [] array;
            nullarray = NULL;
            
            throw FITSexception(tbl_status,"FITStable","read<T>");
        }
        
        for(size_t k = 0; k < static_cast<size_t>(nelem); k+=2)
        {
            if(nullarray[k] && anynull)
                data->push_back(FITSform::dblcomplex(std::numeric_limits<double>::quiet_NaN() ,std::numeric_limits<double>::quiet_NaN()));
            else
                data->push_back(FITSform::dblcomplex(array[k],array[k+1]));
        }
        
        delete [] array;
        nullarray = NULL;        
    }
    
    /**
     * @brief Read string (TFORM 'A') cells as std::string per row.
     * @param data Destination FITScolumn<std::string>.
     * @param fptr Shared pointer to an opened fitsfile.
     * @param row 1-based first row.
     * @throws FITSexception on CFITSIO error.
     */
    template< >
    void FITStable::read( FITScolumn<std::string>* data, const std::shared_ptr<fitsfile>& _fptr_, const size_t& row)
    {
        std::shared_ptr<fitsfile> fptr;
        {
            CFITSIOGuard  guard;
            fptr=_fptr_;
        }

        long nrows = 0; 
        int tbl_status = 0;
        fits_get_num_rows(fptr.get(), &nrows, &tbl_status);
        if(tbl_status)
            throw FITSexception(tbl_status,"FITStable","read<std::vector<std::string>>");

        nrows_cache = static_cast<size_t>(nrows);

        const int64_t nrow   = (static_cast<int64_t>(nrows) - (row-1));
        const int64_t width  = static_cast<int64_t>(data->getWidth()); // chars per string

        // Read each row independently
        // Allocate array of pointers (one per string in this row)
        std::vector<char*> ptrs(static_cast<size_t>(nrow), nullptr);
        std::vector<std::unique_ptr<char[]>> storage;
        storage.reserve(static_cast<size_t>(nrow));

        for(int64_t s = 0; s < nrow; ++s)
        {
            auto buf = std::make_unique<char[]>(static_cast<size_t>(width + 1));
            buf[width] = '\0';
            ptrs[static_cast<size_t>(s)] = buf.get();
            storage.emplace_back(std::move(buf));
        }

        // Read row r+row from FITS (startcol=1 to read all elements of the vector cell)
        if(ffgcvs(fptr.get(),
                  static_cast<int>(data->getPosition()),
                  static_cast<LONGLONG>(row), /* firstrow */
                  1,                              /* firstelem */
                  static_cast<LONGLONG>(nrow),    /* nelem rows to read: 1 row */
                  nullptr,                        /* nulval */
                  ptrs.data(),                    /* array of char* (nstr entries) */
                  nullptr,                        /* anynull */
                  &tbl_status))
        {
            throw FITSexception(tbl_status,"FITStable","read<std::vector<std::string>>");
        }

        // Build the vector for this row
        for(int64_t s = 0; s < nrow; ++s)
        {
            std::string this_str(ptrs[static_cast<size_t>(s)],
                                      static_cast<size_t>(width));
            auto end = this_str.find_last_not_of(' ');
            if(end != std::string::npos)
                this_str.erase(end + 1);
            else
                this_str.clear();

            while(this_str.find_last_of('\0') != std::string::npos)
                this_str.erase(this_str.find_last_of('\0'));

            data->push_back(std::move(this_str));
        }
    }

    /**
     * @brief Read repeated complex<float> vectors (TFORM 'C') into complexVector rows.
     * @param data Destination FITScolumn<complexVector>.
     * @param fptr Shared pointer to an opened fitsfile.
     * @param row 1-based first row.
     */
    template< >
    void FITStable::readVector(FITScolumn< FITSform::complexVector> * data, const std::shared_ptr<fitsfile>& _fptr_, const size_t& row)
    {
        std::shared_ptr<fitsfile> fptr;
        {
            CFITSIOGuard  guard;
            fptr=_fptr_;
        }

        long nrows = 0; 
        int tbl_status = 0;
        fits_get_num_rows(fptr.get(), &nrows, &tbl_status);
        if(tbl_status)
            throw FITSexception(tbl_status,"FITStable","read<FITSform::complexVector>");

        nrows_cache = static_cast<size_t>(nrows);
        int64_t nelem = ( static_cast<int64_t>(nrows)-static_cast<int64_t>(row-1) )* static_cast<int64_t>(data->getNelem())*2;
        
        float* array = new float[nelem];
        char* nullarray = new char[nelem];
        int   anynull   = 0;

        if(ffgcf(fptr.get(), static_cast<int>(data->getType()), static_cast<int>(data->getPosition()), row, 1, nelem/2, array, nullarray, &anynull, &tbl_status))
        {
            delete[] nullarray;
            delete[] array;
            
            throw FITSexception(tbl_status,"FITStable","read<FITSform::complexVector>");
        }
        for(int64_t k = 0; k < nelem; k += data->getNelem()*2)
        {
            FITSform::complexVector tmpv = FITSform::complexVector(data->getNelem());
            
            for(int64_t l = 0; l < data->getNelem(); l++ )
            {
                tmpv[l] = FITSform::complex(array[k+2*l], array[k+2*l+1]);
            }
            
            data->push_back(tmpv);
        }
        delete[] array;
        delete[] nullarray;
        return;
    }

    /**
     * @brief Read repeated complex<double> vectors (TFORM 'M') into dblcomplexVector rows.
     * @param data Destination FITScolumn<dblcomplexVector>.
     * @param fptr Shared pointer to an opened fitsfile.
     * @param row 1-based first row.
     */
    template< >
    void FITStable::readVector(FITScolumn< FITSform::dblcomplexVector> * data, const std::shared_ptr<fitsfile>& _fptr_, const size_t& row)
    {
        std::shared_ptr<fitsfile> fptr;
        {
            CFITSIOGuard  guard;
            fptr=_fptr_;
        }

        long nrows = 0; 
        int tbl_status = 0;
        fits_get_num_rows(fptr.get(), &nrows, &tbl_status);
        if(tbl_status)
            throw FITSexception(tbl_status,"FITStable","read<FITSform::complexVector>");

        nrows_cache = static_cast<size_t>(nrows);
        int64_t nelem = ( static_cast<int64_t>(nrows)-static_cast<int64_t>(row-1) )* static_cast<int64_t>(data->getNelem())*2;
        
        double* array = new double[nelem];
        char* nullarray = new char[nelem];
        int   anynull   = 0;

        if(ffgcf(fptr.get(), static_cast<int>(data->getType()), static_cast<int>(data->getPosition()), row, 1, nelem/2, array, nullarray, &anynull, &tbl_status))
        {
            delete[] nullarray;
            delete[] array;
            
            throw FITSexception(tbl_status,"FITStable","read<FITSform::dblcomplexVector>");
        }
        for(int64_t k = 0; k < nelem; k += data->getNelem()*2)
        {
            FITSform::dblcomplexVector tmpv = FITSform::dblcomplexVector(data->getNelem());
            
            for(int64_t l = 0; l < data->getNelem(); l++ )
            {
                tmpv[l] = FITSform::dblcomplex(array[k+2*l], array[k+2*l+1]);
            }
            
            data->push_back(tmpv);
        }
        delete[] array;
        delete[] nullarray;
        return;
    }
    
    /**
     * @brief Read repeated string vectors (TFORM 'A') into stringVector rows.
     * @param data Destination FITScolumn<std::vector<std::string>>.
     * @param fptr Shared pointer to an opened fitsfile.
     * @param row 1-based first row.
     * @throws FITSexception on CFITSIO error.
     */
    template< >
    void FITStable::readVector(FITScolumn< std::vector<std::string> >* data, const std::shared_ptr<fitsfile>& _fptr_, const size_t& row)
    {
        std::shared_ptr<fitsfile> fptr;
        {
            CFITSIOGuard  guard;
            fptr=_fptr_;
        }

        long nrows = 0; 
        int tbl_status = 0;
        fits_get_num_rows(fptr.get(), &nrows, &tbl_status);
        if(tbl_status)
            throw FITSexception(tbl_status,"FITStable","read<std::vector<std::string>>");

        nrows_cache = static_cast<size_t>(nrows);

        const int64_t nrow   = (static_cast<int64_t>(nrows) - (row-1));
        //const int64_t nstr   = static_cast<int64_t>(data->getNelem()); // strings per row
        const int64_t width  = static_cast<int64_t>(data->getWidth()); // chars per string
        const int64_t repeat = static_cast<int64_t>(data->getNelem()); // strings per row

        const int64_t nstr = repeat; // number of strings per row

        // Read each row independently
        for(int64_t r = 0; r < nrow; ++r)
        {
            // Allocate array of pointers (one per string in this row)
            std::vector<char*> ptrs(static_cast<size_t>(nstr), nullptr);
            std::vector<std::unique_ptr<char[]>> storage;
            storage.reserve(static_cast<size_t>(nstr));

            for(int64_t s = 0; s < nstr; ++s)
            {
                auto buf = std::make_unique<char[]>(static_cast<size_t>(width + 1));
                buf[static_cast<size_t>(width)] = '\0';
                ptrs[static_cast<size_t>(s)] = buf.get();
                storage.emplace_back(std::move(buf));
            }

            // Read row r+row from FITS (startcol=1 to read all elements of the vector cell)
            if(ffgcvs(fptr.get(),
                      static_cast<int>(data->getPosition()),
                      static_cast<LONGLONG>(row + r), /* firstrow */
                      1,                              /* firstelem */
                      static_cast<LONGLONG>(nstr),    /* nelem rows to read: 1 row */
                      nullptr,                        /* nulval */
                      ptrs.data(),                    /* array of char* (nstr entries) */
                      nullptr,                        /* anynull */
                      &tbl_status))
            {
                throw FITSexception(tbl_status,"FITStable","read<std::vector<std::string>>");
            }

            // Build the vector for this row
            std::vector<std::string> out;
            out.reserve(static_cast<size_t>(nstr));
            for(int64_t s = 0; s < nstr; ++s)
            {
                std::string this_str(ptrs[static_cast<size_t>(s)],
                                          static_cast<size_t>(width));
                auto end = this_str.find_last_not_of(' ');
                if(end != std::string::npos)
                    this_str.erase(end + 1);
                else
                    this_str.clear();

                while(this_str.find_last_of('\0') != std::string::npos)
                    this_str.erase(this_str.find_last_of('\0'));

                out.emplace_back(std::move(this_str));
            }

            data->push_back(out);
        }
    }

    /**
     * @brief Write unsigned 32-bit scalars, respecting storage type mapping.
     * @param fptr CFITSIO handle.
     * @param first_row 1-based first row.
     */
    template< >
    void FITScolumn< uint32_t >::write(const std::shared_ptr<fitsfile>& fptr, const int64_t& first_row)
    {
        std::unique_lock<std::shared_mutex> lk(this->data_mtx);

        const auto& data = this->values<uint32_t>();
        if(fptr == nullptr)
        {
            throw FITSexception(FILE_NOT_OPENED,"FITScolumn<T>","write");
        }

        if(data.size() < 1)
        {
            throw FITSexception(NOT_TABLE,"FITScolumn<T>","write");
        }

        int64_t n = 0;
        int tbl_status  = 0;

        for(typename col_map::const_iterator it = data.cbegin(); it != data.cend(); it++)
        {
            if(n >= (first_row-1))
            {
                unsigned long array = static_cast<unsigned int>(*it);

                if(ffpcl(fptr.get(),static_cast<int>(getType()), static_cast<int>(getPosition()), n+1, 1, getNelem(),  &array, &tbl_status))
                {
                    throw FITSexception(tbl_status,"FITStable","write<T>");
                }
            }
            n++;
        }
    }
    
    /**
     * @brief Write complex<float> scalar values to CFITSIO (TFORM 'C').
     * @param fptr Shared pointer to an opened fitsfile.
     * @param first_row 1-based first row to write.
     */
    template< >
    void FITScolumn< FITSform::complex >::write(const std::shared_ptr<fitsfile>& fptr, const int64_t& first_row)
    {
        std::unique_lock<std::shared_mutex> lk(this->data_mtx);

        const auto& data = this->values<FITSform::complex>();
        if(fptr == nullptr)
        {
            throw FITSexception(FILE_NOT_OPENED,"FITScolumn<complex>","write");
        }

        if(data.size() < 1)
        {
            throw FITSexception(NOT_TABLE,"FITScolumn<complex>","write");
        }

        int64_t n = 0;
        int tbl_status = 0;

        for(col_map::const_iterator it = data.cbegin(); it != data.cend(); it++)
        {
            if(n >= (first_row-1))
            {
                float arr[2] = {it->first, it->second};
                
                if(ffpclc(fptr.get(), static_cast<int>(getPosition()), n+1, 1, 1, arr, &tbl_status))
                {
                    throw FITSexception(tbl_status,"FITStable","write<complex>");
                }
            }
            n++;
        }
    }

    /**
     * @brief Write complex<double> scalar values to CFITSIO (TFORM 'M').
     * @param fptr Shared pointer to an opened fitsfile.
     * @param first_row 1-based first row to write.
     */
    template< >
    void FITScolumn<FITSform::dblcomplex>::write(const std::shared_ptr<fitsfile>& fptr, const int64_t& first_row)
    {
        std::unique_lock<std::shared_mutex> lk(this->data_mtx);

        const auto& data = this->values<FITSform::dblcomplex>();
        if(fptr == nullptr)
        {
            throw FITSexception(FILE_NOT_OPENED,"FITScolumn<dblcomplex>","write");
        }

        if(data.size() < 1)
        {
            throw FITSexception(NOT_TABLE,"FITScolumn<dblcomplex>","write");
        }

        int64_t n = 0;
        int tbl_status = 0;

        for(col_map::const_iterator it = data.cbegin(); it != data.cend(); it++)
        {
            if(n >= (first_row-1))
            {
                double arr[2] = {it->first, it->second};
                
                if(ffpclm(fptr.get(), static_cast<int>(getPosition()), n+1, 1, 1, arr, &tbl_status))
                {
                    throw FITSexception(tbl_status,"FITStable","write<dblcomplex>");
                }
            }
            n++;
        }
    }
    
    /**
     * @brief Write string scalar values to CFITSIO (TFORM 'A').
     * @param fptr Shared pointer to an opened fitsfile.
     * @param first_row 1-based first row to write.
     */
    template< >
    void FITScolumn<std::string>::write(const std::shared_ptr<fitsfile>& fptr, const int64_t& first_row)
    {
        std::unique_lock<std::shared_mutex> lk(this->data_mtx);

        const auto& data = this->values<std::string>();
        if(fptr == nullptr)
            throw FITSexception(FILE_NOT_OPENED,"FITScolumn<std::string>","write");

        if(data.size() < 1)
            throw FITSexception(NOT_TABLE,"FITScolumn<std::string>","write");

        int64_t n = 0;
        int tbl_status = 0;
        const bool fixedW = isFixedWidth();
        const int64_t fixedLen = getWidth();

        for(col_map::const_iterator it = data.cbegin(); it != data.cend(); it++)
        {
            if(n >= (first_row-1))
            {
                if(fixedW)
                {
                    // Pad or truncate to exactly getWidth() chars, then write as fixed-width buffer
                    std::string padded = *it;
                    padded.resize(static_cast<size_t>(fixedLen), ' ');
                    char* str = const_cast<char*>(padded.c_str());
                    if(ffpcls(fptr.get(), static_cast<int>(getPosition()), n+1, 1, 1, &str, &tbl_status))
                        throw FITSexception(tbl_status,"FITStable","write<std::string:fixed>");
                }
                else
                {
                    char* str = const_cast<char*>(it->c_str());
                    if(ffpcls(fptr.get(), static_cast<int>(getPosition()), n+1, 1, 1, &str, &tbl_status))
                        throw FITSexception(tbl_status,"FITStable","write<std::string>");
                }
            }
            n++;
        }
    }
    
    /**
     * @brief Write repeated int8 vectors to CFITSIO.
     * @param fptr Shared pointer to an opened fitsfile.
     * @param first_row 1-based first row to write.
     */
    template<>
    void FITScolumn<FITSform::int8Vector>::write(const std::shared_ptr<fitsfile>& fptr, const int64_t& first_row)
    {
        std::unique_lock<std::shared_mutex> lk(this->data_mtx);

        const auto& data = this->values<FITSform::int8Vector>();
        if(!fptr)
            throw FITSexception(FILE_NOT_OPENED,"FITScolumn<int8Vector>","write");
        
        if(data.empty())
        {
            throw FITSexception(NOT_TABLE,"FITScolumn<int8Vector>","write");
        }

        const int64_t nelem = getNelem();
        int8_t* buffer = new int8_t[nelem];
        int tbl_status = 0;
        size_t row = 0;

        for(auto it = data.cbegin(); it != data.cend(); ++it, ++row)
        {
            if(row < static_cast<size_t>(first_row-1)) 
                continue;

            for(int64_t i=0;i<nelem;++i)
                buffer[i] = (i < static_cast<int64_t>(it->size())) ? (*it)[static_cast<size_t>(i)] : int8_t(0);
            if(ffpcl(fptr.get(), static_cast<int>(getType()), static_cast<int>(getPosition()), row+1, 1, nelem, buffer, &tbl_status))
            {
                delete [] buffer;
                throw FITSexception(tbl_status,"FITScolumn<int8Vector>","write");
            }
        }
        delete [] buffer;
    }

    /**
     * @brief Write repeated uint8 vectors to CFITSIO.
     * @param fptr Shared pointer to an opened fitsfile.
     * @param first_row 1-based first row to write.
     */
    template<>
    void FITScolumn<FITSform::uint8Vector>::write(const std::shared_ptr<fitsfile>& fptr, const int64_t& first_row)
    {
        std::unique_lock<std::shared_mutex> lk(this->data_mtx);
        
        const auto& data = this->values<FITSform::uint8Vector>();
        if(!fptr)
            throw FITSexception(FILE_NOT_OPENED,"FITScolumn<uint8Vector>","write");

        if(data.empty())
            throw FITSexception(NOT_TABLE,"FITScolumn<uint8Vector>","write");

        const int64_t nelem = getNelem();
        uint8_t* buffer = new uint8_t[nelem];
        int tbl_status = 0;
        size_t row = 0;

        for(auto it = data.cbegin(); it != data.cend(); ++it, ++row)
        {
            if(row < static_cast<size_t>(first_row-1))
                continue;
            for(int64_t i=0;i<nelem;++i)
                buffer[i] = (i < static_cast<int64_t>(it->size())) ? (*it)[static_cast<size_t>(i)] : uint8_t(0);
            
            if(ffpcl(fptr.get(), static_cast<int>(getType()), static_cast<int>(getPosition()), row+1, 1, nelem, buffer, &tbl_status))
            {
                delete [] buffer;
                throw FITSexception(tbl_status,"FITScolumn<uint8Vector>","write");
            }
        }
        delete [] buffer;
    }

    /**
     * @brief Write repeated int16 vectors to CFITSIO.
     * @param fptr Shared pointer to an opened fitsfile.
     * @param first_row 1-based first row to write.
     */
    template<>
    void FITScolumn<FITSform::int16Vector>::write(const std::shared_ptr<fitsfile>& fptr, const int64_t& first_row)
    {
        std::unique_lock<std::shared_mutex> lk(this->data_mtx);

        const auto& data = this->values<FITSform::int16Vector>();
        if(!fptr)
            throw FITSexception(FILE_NOT_OPENED,"FITScolumn<int16Vector>","write");

        if(data.empty())
            throw FITSexception(NOT_TABLE,"FITScolumn<int16Vector>","write");

        const int64_t nelem = getNelem();
        int16_t* buffer = new int16_t[nelem];
        int tbl_status = 0;
        size_t row=0;

        for(auto it=data.cbegin(); it!=data.cend(); ++it,++row)
        {
            if(row < static_cast<size_t>(first_row-1))
                continue;
            
            for(int64_t i=0;i<nelem;++i)
                buffer[i] = (i < static_cast<int64_t>(it->size())) ? (*it)[static_cast<size_t>(i)] : int16_t(0);

            if(ffpcl(fptr.get(), static_cast<int>(getType()), static_cast<int>(getPosition()), row+1, 1, nelem, buffer, &tbl_status))
            {
                delete [] buffer;
                throw FITSexception(tbl_status,"FITScolumn<int16Vector>","write");
            }
        }
        delete [] buffer;
    }

    /**
     * @brief Write repeated uint16 vectors to CFITSIO.
     * @param fptr Shared pointer to an opened fitsfile.
     * @param first_row 1-based first row to write.
     */
    template<>
    void FITScolumn<FITSform::uint16Vector>::write(const std::shared_ptr<fitsfile>& fptr, const int64_t& first_row)
    {
        std::unique_lock<std::shared_mutex> lk(this->data_mtx);

        const auto& data = this->values<FITSform::uint16Vector>();
        if(!fptr)
            throw FITSexception(FILE_NOT_OPENED,"FITScolumn<uint16Vector>","write");

        if(data.empty())
        {
            throw FITSexception(NOT_TABLE,"FITScolumn<uint16Vector>","write");
        }
        
        const int64_t nelem = getNelem();
        uint16_t* buffer = new uint16_t[nelem];
        int tbl_status = 0;
        size_t row=0;
        const int cfitsType = static_cast<int>(getType());// getCFITSIOStorageType(); // maps tuint/tulong -> tlong
        
        for(auto it=data.cbegin(); it!=data.cend(); ++it,++row)
        {
            if(row < static_cast<size_t>(first_row-1))
                continue;

            for(int64_t i=0;i<nelem;++i) buffer[i] = (i < static_cast<int64_t>(it->size())) ? (*it)[static_cast<size_t>(i)] : uint16_t(0);
            if(ffpcl(fptr.get(), cfitsType, static_cast<int>(getPosition()), row+1, 1, nelem, buffer, &tbl_status))
            {
                delete [] buffer;
                throw FITSexception(tbl_status,"FITScolumn<uint16Vector>","write");
            }
        }
        delete [] buffer;
    }

    /**
     * @brief Write repeated int32 vectors to CFITSIO (handles tint and tlong).
     * @param fptr CFITSIO handle.
     * @param first_row 1-based first row.
     */
    template<>
    void FITScolumn<FITSform::int32Vector>::write(const std::shared_ptr<fitsfile>& fptr, const int64_t& first_row)
    {
        std::unique_lock<std::shared_mutex> lk(this->data_mtx);

        const auto& data = this->values<FITSform::int32Vector>();

        if(!fptr)
            throw FITSexception(FILE_NOT_OPENED,"FITScolumn<int32Vector>","write");
        
        if(data.empty())
            throw FITSexception(NOT_TABLE,"FITScolumn<int32Vector>","write");
        
        const int64_t nelem = getNelem();

        int tbl_status = 0;
        size_t row=0;

        if (getType() == tint)
        {
            int* buffer = new int[nelem];
            
            for(auto it=data.cbegin(); it!=data.cend(); ++it,++row)
            {
                if(row < static_cast<size_t>(first_row-1))
                    continue;
                
                for(int64_t i=0;i<nelem;++i)
                    buffer[i] = (i < static_cast<int64_t>(it->size())) ? static_cast<int>((*it)[static_cast<size_t>(i)]) : (long)0;
                
                if(ffpcl(fptr.get(), static_cast<int>(getType()), static_cast<int>(getPosition()), row+1, 1, nelem, buffer, &tbl_status))
                { 
                    delete [] buffer;
                    throw FITSexception(tbl_status,"FITScolumn<int32Vector>","write");
                }
            }
            delete [] buffer;
        }
        else if (getType() == tlong)
        {
            long* buffer = new long[nelem];
            
            for(auto it=data.cbegin(); it!=data.cend(); ++it,++row)
            {
                if(row < static_cast<size_t>(first_row-1))
                    continue;
                
                for(int64_t i=0;i<nelem;++i)
                    buffer[i] = (i < static_cast<int64_t>(it->size())) ? static_cast<long>((*it)[static_cast<size_t>(i)]) : (long)0;
                
                if(ffpcl(fptr.get(), static_cast<int>(getType()), static_cast<int>(getPosition()), row+1, 1, nelem, buffer, &tbl_status))
                { 
                    delete [] buffer;
                    throw FITSexception(tbl_status,"FITScolumn<int32Vector>","write");
                }
            }
            delete [] buffer;
        }
    }

    /**
     * @brief Write repeated uint32 vectors to CFITSIO (handles tuint and tulong mappings).
     * @param fptr CFITSIO handle.
     * @param first_row 1-based first row.
     */
    template<>
    void FITScolumn<FITSform::uint32Vector>::write(const std::shared_ptr<fitsfile>& fptr, const int64_t& first_row)
    {
        std::unique_lock<std::shared_mutex> lk(this->data_mtx);

        const auto& data = this->values<FITSform::uint32Vector>();

        if(!fptr)
            throw FITSexception(FILE_NOT_OPENED,"FITScolumn<uint32Vector>","write");
        if(data.empty())
            throw FITSexception(NOT_TABLE,"FITScolumn<uint32Vector>","write");

        const int64_t nelem = getNelem();

        int tbl_status = 0;
        size_t row=0;
        const int cfitsType =  static_cast<int>(getType());// getCFITSIOStorageType(); // maps tuint/tulong -> tlong

        if(getType() == tuint)
        {
            unsigned int* buffer = new unsigned int[nelem];
            
            for(auto it=data.cbegin(); it!=data.cend(); ++it,++row)
            {
                if(row < static_cast<size_t>(first_row-1))
                    continue;

                for(int64_t i=0;i<nelem;++i)
                    buffer[i] = (i < static_cast<int64_t>(it->size())) ? static_cast<unsigned int>((*it)[static_cast<size_t>(i)]) :  (unsigned int)0;
                if(ffpcl(fptr.get(), cfitsType, static_cast<int>(getPosition()), row+1, 1, nelem, buffer, &tbl_status))
                {
                    delete [] buffer;
                    throw FITSexception(tbl_status,"FITScolumn<uint32Vector>","write");
                }
            }
            
            delete [] buffer;
        }
        else if (getType() == tulong)
        {
            unsigned long* buffer = new unsigned long[nelem];
            
            for(auto it=data.cbegin(); it!=data.cend(); ++it,++row)
            {
                if(row < static_cast<size_t>(first_row-1))
                    continue;

                for(int64_t i=0;i<nelem;++i)
                    buffer[i] = (i < static_cast<int64_t>(it->size())) ? static_cast<unsigned long>((*it)[static_cast<size_t>(i)]) :  0ul;
                if(ffpcl(fptr.get(), cfitsType, static_cast<int>(getPosition()), row+1, 1, nelem, buffer, &tbl_status))
                {
                    delete [] buffer;
                    throw FITSexception(tbl_status,"FITScolumn<uint32Vector>","write");
                }
            }
            
            delete [] buffer;
        }
    }

    /**
     * @brief Write repeated int64 vectors to CFITSIO.
     * @param fptr CFITSIO handle.
     * @param first_row 1-based first row.
     */
    template<>
    void FITScolumn<FITSform::int64Vector>::write(const std::shared_ptr<fitsfile>& fptr, const int64_t& first_row)
    {
        std::unique_lock<std::shared_mutex> lk(this->data_mtx);

        const auto& data = this->values<FITSform::int64Vector>();
        if(!fptr)
            throw FITSexception(FILE_NOT_OPENED,"FITScolumn<int64Vector>","write");

        if(data.empty())
            throw FITSexception(NOT_TABLE,"FITScolumn<int64Vector>","write");

        const int64_t nelem = getNelem();
        int64_t* buffer = new int64_t[nelem];
        int tbl_status = 0;
        size_t row=0;

        for(auto it=data.cbegin(); it!=data.cend(); ++it,++row)
        {
            if(row < static_cast<size_t>(first_row-1))
                continue;

            for(int64_t i=0;i<nelem;++i)
                buffer[i] = (i < static_cast<int64_t>(it->size())) ? (*it)[static_cast<size_t>(i)] : int64_t(0);

            if(ffpcl(fptr.get(), static_cast<int>(getType()), static_cast<int>(getPosition()), row+1, 1, nelem, buffer, &tbl_status))
            {
                delete [] buffer;
                throw FITSexception(tbl_status,"FITScolumn<int64Vector>","write");
            }
        }
        delete [] buffer;
    }

    /**
     * @brief Write repeated uint64 vectors to CFITSIO.
     * @param fptr CFITSIO handle.
     * @param first_row 1-based first row.
     */
    template<>
    void FITScolumn<FITSform::uint64Vector>::write(const std::shared_ptr<fitsfile>& fptr, const int64_t& first_row)
    {
        std::unique_lock<std::shared_mutex> lk(this->data_mtx);

        const auto& data = this->values<FITSform::uint64Vector>();

        if(!fptr)
            throw FITSexception(FILE_NOT_OPENED,"FITScolumn<uint64Vector>","write");

        if(data.empty())
            throw FITSexception(NOT_TABLE,"FITScolumn<uint64Vector>","write");

        const int64_t nelem = getNelem();
        uint64_t* buffer = new uint64_t[nelem];
        int tbl_status = 0;
        size_t row=0;
        for(auto it=data.cbegin(); it!=data.cend(); ++it,++row)
        {
            if(row < static_cast<size_t>(first_row-1))
                continue;
            for(int64_t i=0;i<nelem;++i) buffer[i] = (i < static_cast<int64_t>(it->size())) ? (*it)[static_cast<size_t>(i)] : uint64_t(0);
            if(ffpcl(fptr.get(), static_cast<int>(getType()), static_cast<int>(getPosition()), row+1, 1, nelem, buffer, &tbl_status))
            { delete [] buffer; throw FITSexception(tbl_status,"FITScolumn<uint64Vector>","write"); }
        }
        delete [] buffer;
    }

    /**
     * @brief Write repeated float vectors to CFITSIO.
     * @param fptr CFITSIO handle.
     * @param first_row 1-based first row.
     */
    template<>
    void FITScolumn<FITSform::floatVector>::write(const std::shared_ptr<fitsfile>& fptr, const int64_t& first_row)
    {
        std::unique_lock<std::shared_mutex> lk(this->data_mtx);

        const auto& data = this->values<FITSform::floatVector>();
        
        if(!fptr)
            throw FITSexception(FILE_NOT_OPENED,"FITScolumn<floatVector>","write");

        if(data.empty())
            throw FITSexception(NOT_TABLE,"FITScolumn<floatVector>","write");

        const int64_t nelem = getNelem();
        float* buffer = new float[nelem];
        int tbl_status = 0;
        size_t row=0;

        for(auto it=data.cbegin(); it!=data.cend(); ++it,++row)
        {
            if(row < static_cast<size_t>(first_row-1))
                continue;

            for(int64_t i=0;i<nelem;++i)
                buffer[i] = (i < static_cast<int64_t>(it->size())) ? (*it)[static_cast<size_t>(i)] : std::numeric_limits<float>::quiet_NaN();

            if(ffpcl(fptr.get(), static_cast<int>(getType()), static_cast<int>(getPosition()), row+1, 1, nelem, buffer, &tbl_status))
            {
                delete [] buffer;
                throw FITSexception(tbl_status,"FITScolumn<floatVector>","write");
            }
        }
        delete [] buffer;
    }

    /**
     * @brief Write repeated double vectors to CFITSIO.
     * @param fptr CFITSIO handle.
     * @param first_row 1-based first row.
     */
    template<>
    void FITScolumn<FITSform::doubleVector>::write(const std::shared_ptr<fitsfile>& fptr, const int64_t& first_row)
    {
        std::unique_lock<std::shared_mutex> lk(this->data_mtx);

        const auto& data = this->values<FITSform::doubleVector>();

        if(!fptr)
            throw FITSexception(FILE_NOT_OPENED,"FITScolumn<doubleVector>","write");
        
        if(data.empty())
            throw FITSexception(NOT_TABLE,"FITScolumn<doubleVector>","write");
    
        const int64_t nelem = getNelem();
        double* buffer = new double[nelem];
        int tbl_status = 0;
        size_t row=0;

        for(auto it=data.cbegin(); it!=data.cend(); ++it,++row)
        {
            if(row < static_cast<size_t>(first_row-1))
                continue;

            for(int64_t i=0;i<nelem;++i)
                buffer[i] = (i < static_cast<int64_t>(it->size())) ? (*it)[static_cast<size_t>(i)] : std::numeric_limits<double>::quiet_NaN();

            if(ffpcl(fptr.get(), static_cast<int>(getType()), static_cast<int>(getPosition()), row+1, 1, nelem, buffer, &tbl_status))
            {
                delete [] buffer;
                throw FITSexception(tbl_status,"FITScolumn<doubleVector>","write");
            }
        }
        delete [] buffer;
    }

    /**
     * @brief Write repeated complex<float> vectors to CFITSIO (TFORM 'C').
     * @param fptr CFITSIO handle.
     * @param first_row 1-based first row.
     */
    template<>
    void FITScolumn<FITSform::complexVector>::write(const std::shared_ptr<fitsfile>& fptr, const int64_t& first_row)
    {
        std::unique_lock<std::shared_mutex> lk(this->data_mtx);

        const auto& data = this->values<FITSform::complexVector>();
        if(!fptr) throw FITSexception(FILE_NOT_OPENED,"FITScolumn<complexVector>","write");
        if(data.empty()) throw FITSexception(NOT_TABLE,"FITScolumn<complexVector>","write");
        const int64_t nelem = getNelem();
        float* buffer = new float[nelem*2];
        int tbl_status = 0;
        size_t row=0;
        for(auto it=data.cbegin(); it!=data.cend(); ++it,++row)
        {
            if(row < static_cast<size_t>(first_row-1)) continue;
            int64_t pos=0;
            for(int64_t i=0;i<nelem;++i)
            {
                if(i < static_cast<int64_t>(it->size()))
                {
                    buffer[pos]   = it->at(static_cast<size_t>(i)).first;
                    buffer[pos+1] = it->at(static_cast<size_t>(i)).second;
                }
                else
                {
                    buffer[pos]   = std::numeric_limits<float>::quiet_NaN();
                    buffer[pos+1] = std::numeric_limits<float>::quiet_NaN();
                }
                pos+=2;
            }
            if(ffpcl(fptr.get(), static_cast<int>(getType()), static_cast<int>(getPosition()), row+1, 1, nelem, buffer, &tbl_status))
            { delete [] buffer; throw FITSexception(tbl_status,"FITScolumn<complexVector>","write"); }
        }
        delete [] buffer;
    }

    /**
     * @brief Write repeated complex<double> vectors to CFITSIO (TFORM 'M').
     * @param fptr CFITSIO handle.
     * @param first_row 1-based first row.
     */
    template<>
    void FITScolumn<FITSform::dblcomplexVector>::write(const std::shared_ptr<fitsfile>& fptr, const int64_t& first_row)
    {
        std::unique_lock<std::shared_mutex> lk(this->data_mtx);

        const auto& data = this->values<FITSform::dblcomplexVector>();

        if(!fptr)
            throw FITSexception(FILE_NOT_OPENED,"FITScolumn<dblcomplexVector>","write");

        if(data.empty())
            throw FITSexception(NOT_TABLE,"FITScolumn<dblcomplexVector>","write");

        const int64_t nelem = getNelem();
        double* buffer = new double[nelem*2];
        int tbl_status = 0;
        size_t row=0;

        for(auto it=data.cbegin(); it!=data.cend(); ++it,++row)
        {
            if(row < static_cast<size_t>(first_row-1)) continue;
            int64_t pos=0;
            for(int64_t i=0;i<nelem;++i)
            {
                if(i < static_cast<int64_t>(it->size()))
                {
                    buffer[pos]   = it->at(static_cast<size_t>(i)).first;
                    buffer[pos+1] = it->at(static_cast<size_t>(i)).second;
                }
                else
                {
                    buffer[pos]   = std::numeric_limits<double>::quiet_NaN();
                    buffer[pos+1] = std::numeric_limits<double>::quiet_NaN();
                }
                pos+=2;
            }
            if(ffpcl(fptr.get(), static_cast<int>(getType()), static_cast<int>(getPosition()), row+1, 1, nelem, buffer, &tbl_status))
            {
                delete [] buffer;
                throw FITSexception(tbl_status,"FITScolumn<dblcomplexVector>","write");
            }
        }
        delete [] buffer;
    }
    
    /**
     * @brief Write repeated string vectors to CFITSIO (TFORM 'A').
     * @param fptr CFITSIO handle.
     * @param first_row 1-based first row.
     */
    template<>
    void FITScolumn<FITSform::stringVector>::write(const std::shared_ptr<fitsfile>& fptr, const int64_t& first_row)
    {
        std::unique_lock<std::shared_mutex> lk(this->data_mtx);

        const auto& data = this->values<FITSform::stringVector>();

        if(fptr == nullptr)
            throw FITSexception(FILE_NOT_OPENED,"FITScolumn<stringVector>","write");
        if(data.size() < 1)
            throw FITSexception(NOT_TABLE,"FITScolumn<stringVector>","write");

        const int64_t nelem  = getNelem(); // strings per row
        const int64_t width  = getWidth();   // chars per string
        const int64_t nstr   = nelem; // total chars per row

        size_t row = 0;
        int tbl_status = 0;

        // Per-row stable storage to keep char* alive during the CFITSIO call
        std::vector<std::string> storage;
        storage.reserve(static_cast<size_t>(nstr));
        std::vector<char*> ptrs;
        ptrs.reserve(static_cast<size_t>(nstr));

        for(auto it = data.cbegin(); it != data.cend(); ++it, ++row)
        {
            if(row < static_cast<size_t>(first_row-1)) continue;

            storage.clear();
            ptrs.clear();

            // Prepare nstr strings padded to width and collect char* pointers
            for(int64_t k = 0; k < nstr; ++k)
            {
                std::string tmp = (k < static_cast<int64_t>(it->size()) && !it->at(static_cast<size_t>(k)).empty())
                                  ? it->at(static_cast<size_t>(k))
                                  : "NULL";
                if(tmp.size() > static_cast<size_t>(width))
                    tmp.resize(static_cast<size_t>(width));     // truncate
                else
                    tmp.resize(static_cast<size_t>(width), ' '); // pad with spaces

                storage.emplace_back(std::move(tmp));
                ptrs.push_back(const_cast<char*>(storage.back().c_str()));
            }

            // Write the whole row's vector in one call
            if(ffpcls(fptr.get(),
                      static_cast<int>(getPosition()),
                      static_cast<LONGLONG>(row+1),   // firstrow
                      1,                               // firstelem
                      static_cast<LONGLONG>(nstr),     // nelem = number of strings
                      ptrs.data(),
                      &tbl_status))
            {
                throw FITSexception(tbl_status,"FITScolumn<stringVector>","write");
            }
        }
    }

    /**
     * @brief Write scalar logicals (L/bit) to CFITSIO.
     * @details Supports tlogical (uses ffpcl) and tbit (uses ffpclx).
     * @param fptr CFITSIO handle.
     * @param first_row 1-based first row.
     */
    template<>
    void FITScolumn<bool>::write(const std::shared_ptr<fitsfile>& fptr, const int64_t& first_row)
    {
        std::unique_lock<std::shared_mutex> lk(this->data_mtx);

        const auto& data = this->values<bool>();

        if(!fptr)
            throw FITSexception(FILE_NOT_OPENED,"FITScolumn<char*>","write");
        if(data.size() < 1)
            throw FITSexception(NOT_TABLE,"FITScolumn<char*>","write");

        int tbl_status = 0;
        size_t row = 0;

        if(getType() == tlogical)
        {
            for(col_map::const_iterator it = data.cbegin(); it != data.cend(); ++it, ++row)
            {
                if(row < static_cast<size_t>(first_row-1))
                    continue;

                char val = (*it) ? 1 : 0;

                if(ffpcl(fptr.get(),
                         static_cast<int>(getType()),          // should be tlogical
                         static_cast<int>(getPosition()),
                        static_cast<LONGLONG>(row+1),
                        1,                                     // firstelem
                        1,                                     // nelem
                        &val,
                        &tbl_status))
                {
                    throw FITSexception(tbl_status,"FITScolumn<char*>","write");
                }
            }
        }
        else if (getType() == tbit)
        {
            for(col_map::const_iterator it = data.cbegin(); it != data.cend(); ++it, ++row)
            {
                if(row < static_cast<size_t>(first_row-1))
                    continue;

                char val = (*it) ? 1 : 0;

                if(ffpclx(fptr.get(),
                            static_cast<int>(getPosition()),
                            static_cast<LONGLONG>(row+1),
                            1,                                     // firstelem
                            1,                                     // nelem
                            &val,
                            &tbl_status))
                {
                    throw FITSexception(tbl_status,"FITScolumn<char*>","write");
                }
            }
        }
    }

    /**
     * @brief Write repeated logicals to CFITSIO (L or X).
     * @details Supports tlogical (ffpcll) and tbit (ffpclx).
     * @param fptr CFITSIO handle.
     * @param first_row 1-based first row.
     */
    template<>
    void FITScolumn< FITSform::boolVector >::write(const std::shared_ptr<fitsfile>& fptr, const int64_t& first_row)
    {
        std::unique_lock<std::shared_mutex> lk(this->data_mtx);

        const auto& data = this->values<FITSform::boolVector>();

        if(!fptr)
        {
            throw FITSexception(FILE_NOT_OPENED,"FITScolumn<std::vector<FITSform::boolVector>","write");
        }
        
        if(data.empty())
        {
            throw FITSexception(NOT_TABLE,"FITScolumn<std::vector<FITSform::boolVector>","write");
        }

        const int64_t nelem = getNelem(); // number of logicals per cell
        int tbl_status = 0;
        size_t row = 0;

        

        for(auto it = data.cbegin(); it != data.cend(); ++it, ++row)
        {
            if(row < static_cast<size_t>(first_row-1))
                    continue;

            if(getType() == tlogical)
            {

                std::vector<char> buffer(static_cast<size_t>(nelem), false);

                for(int64_t i = 0; i < nelem; ++i)
                    buffer[static_cast<size_t>(i)] = (it->at(static_cast<size_t>(i))) ? 1 : 0;

                if(ffpcll(fptr.get(),
                         static_cast<int>(getPosition()),
                         static_cast<LONGLONG>(row+1),
                         1,                                      // firstelem
                         nelem,                                  // nelem
                         buffer.data(),
                         &tbl_status))
                {
                    throw FITSexception(tbl_status,"FITScolumn<std::vector<FITSform::boolVector>","write");
                }
            }
            else if( getType() == tbit )
            {
                std::vector<char> buffer(static_cast<size_t>(nelem), 0x0);

                for(int64_t i = 0; i < nelem; ++i)
                    buffer[static_cast<size_t>(i)] = (it->at(static_cast<size_t>(i))) ? 1 : 0;

                if(ffpclx(fptr.get(),
                         static_cast<int>(getPosition()),
                         static_cast<LONGLONG>(row+1),
                         1,                                      // firstelem
                         nelem,                                  // nelem
                         buffer.data(),
                         &tbl_status))
                {
                    throw FITSexception(tbl_status,"FITScolumn<std::vector<FITSform::boolVector>","write");
                }
            }
        }

    }

    /**
     * @brief Read scalar logical from CFITSIO into bool.
     * @details Supports both tlogical (ffgcvl) and tbit (ffgcx).
     * @param data Destination FITScolumn<bool>.
     * @param fptr Shared ptr to opened fitsfile.
     * @param row 1-based first row.
     */
    template<>
    void FITStable::read(FITScolumn<bool>* data, const std::shared_ptr<fitsfile>& _fptr_, const size_t& row)
    {
        std::shared_ptr<fitsfile> fptr;
        {
            CFITSIOGuard guard;
            fptr = _fptr_;
        }

        if(!fptr)
            throw FITSexception(FILE_NOT_OPENED,"FITStable","read<bool>");

        long nrows = 0;
        int status = 0;
        fits_get_num_rows(fptr.get(), &nrows, &status);
        if(status)
            throw FITSexception(status,"FITStable","read<bool>");

        nrows_cache = static_cast<size_t>(nrows);

        const LONGLONG nrow = static_cast<LONGLONG>(static_cast<int64_t>(nrows) - (static_cast<int64_t>(row) - 1));
        
        if(nrow <= 0)
            return;

        std::unique_ptr<char[]> values(new char[nrow]);

        if (data->getType() == tlogical)
        {
                
            // CFITSIO logical reader returns 'T'/'F' in values; nullarray marks nulls when anynull != 0.
            const char nulval = 'F'; // default for nulls
            int anynul = 0;

            if(ffgcvl(fptr.get(),
                        static_cast<int>(data->getPosition()),
                        static_cast<LONGLONG>(row),   // firstrow
                        static_cast<LONGLONG>(1),     // firstelem
                        static_cast<LONGLONG>(nrow),  // nelem
                        nulval,
                        values.get(),
                        &anynul,
                        &status))
            {
                throw FITSexception(status,"FITStable","read<bool>");
            }

            for(LONGLONG i = 0; i < nrow; ++i)
            {
                // Allocate C-string "T"/"F" per row
                bool out = false;
                out |= (values[static_cast<size_t>(i)] == 0x1 ||  values[static_cast<size_t>(i)] == 'T' || values[static_cast<size_t>(i)] == 't');
                data->push_back(out);
            }

            return;
        }
        else if (data->getType() == tbit)
        {
            for( int64_t irow =0; irow < static_cast<int64_t>(nrows); ++irow )
            {
                if(irow < static_cast<int64_t>(row-1))
                    continue;
            
                if(ffgcx(   fptr.get(),
                            static_cast<int>(data->getPosition()),
                            static_cast<LONGLONG>(irow+1),   // firstrow
                            static_cast<LONGLONG>(1),     // firstelem
                            static_cast<LONGLONG>(1),  // nelem
                            values.get(),
                            &status))
                {
                    throw FITSexception(status,"FITStable","read<bool>");
                }

                // Allocate C-string "T"/"F" per row
                bool out = false;
                out |= (values[0] == 0x1 ||  values[0] == 'T' || values[0] == 't');
                data->push_back(out);
            }
            return;
        }

        throw FITSexception(BAD_TFORM_DTYPE,"FITStable::read<bool>","Unsupported dtype for char* column");

    }

    /**
     * @brief Read repeated logicals (tlogical or tbit) into boolVector rows.
     * @param data Destination FITScolumn<FITSform::boolVector>.
     * @param fptr Shared ptr to opened fitsfile.
     * @param row 1-based first row.
     */
    template<>
    void FITStable::readVector(FITScolumn<FITSform::boolVector>* data, const std::shared_ptr<fitsfile>& _fptr_, const size_t& row)
    {
        std::shared_ptr<fitsfile> fptr;
        {
            CFITSIOGuard guard;
            fptr = _fptr_;
        }
        
        if(!fptr)
            throw FITSexception(FILE_NOT_OPENED,"FITStable","readVector<bool>");

        long nrows = 0;
        int status = 0;
        fits_get_num_rows(fptr.get(), &nrows, &status);
        
        if(status)
            throw FITSexception(status,"FITStable","readVector<bool>");
        
        nrows_cache = static_cast<size_t>(nrows);

        const LONGLONG nrow   = static_cast<LONGLONG>(static_cast<int64_t>(nrows) - (static_cast<int64_t>(row) - 1));
        const LONGLONG nelem  = static_cast<LONGLONG>(data->getNelem());
        
        if(nrow <= 0 || nelem <= 0)
            return;

        std::unique_ptr<char[]> values(new char[nelem]);

        // Read each row's repeated logical elements
        for(LONGLONG r = 0; r < nrow; ++r)
        {
            if(data->getType() == tlogical)
            {
                const char nulval = 'F'; // default for nulls            
                int anynull = 0;
                
                if(ffgcvl(fptr.get(),
                          static_cast<int>(data->getPosition()),
                          static_cast<LONGLONG>(row + r), // firstrow
                          1,                              // firstelem
                          nelem,                          // number of elements in this row's cell
                          nulval,
                          values.get(),
                          &anynull,
                          &status))
                {
                    throw FITSexception(status,"FITStable","readVector<bool>");
                }
            
                FITSform::boolVector out;
                for(LONGLONG e = 0; e < nelem; ++e)
                {
                    bool cstr = false;
                    cstr |=  (values[static_cast<size_t>(e)] == 0x1 ||  values[static_cast<size_t>(e)] == 'T' || values[static_cast<size_t>(e)] == 't');
                    out.push_back(cstr);
                }
                data->push_back(out);
                
            }
            else if (data->getType() == tbit)
            {
                if(ffgcx(fptr.get(),
                         static_cast<int>(data->getPosition()),
                         static_cast<LONGLONG>(row + r), // firstrow
                         1,                              // firstelem
                         nelem,                          // number of elements in this row's cell
                         values.get(),
                         &status))
                {
                    throw FITSexception(status,"FITStable","readVector<bool>");
                }
                
                FITSform::boolVector out;
                out.reserve(static_cast<size_t>(nelem));
                for(LONGLONG e = 0; e < nelem; ++e)
                {
                    bool val = false;
                    val |= (values[static_cast<size_t>(e)] == 0x1 ||  values[static_cast<size_t>(e)] == 'T' || values[static_cast<size_t>(e)] == 't');
                    out.push_back(val);
                }
                data->push_back(out);

            }
        }

    }

#pragma endregion

#pragma region -- ctor/dtor

    /**
     @brief Default Constructor
     @details Construct an empty DSL::FITStable instance.
     */
    FITStable::FITStable():fcolumns(),ftbl_type(ttype::tbinary),hdu(FITShdu()),nrows_cache(0)
    {
        hdu.ValueForKey("XTENSION","BINTABLE",fChar);
        hdu.ValueForKey("BITPIX",(uint16_t) 8,"Number of bits per data pixel");
        hdu.ValueForKey("NAXIS",(uint16_t) 2,"Number of data axes");
    }

    /**
     @brief Create empty table with extention name
     @details Construct an empty DSL::FITStable instance.
     */
    FITStable::FITStable(const std::string& name):FITStable()
    {
        hdu.ValueForKey("EXTNAME",name,fChar);
    }
    
    /**
     @brief Constructor
     @details Construct DSL::FITStable instance from specific HDU block of a fitsfile.

     @param fits pointer to a fits file that is already opened.
     @param iHDU index of the HDU block of interest that contains the FITS table
     @throw invalid_argument if the fitsfile haven't been open properly. This may occurs if you failed to open the FITS file.
     @throw invalid_argument if the HDU block you wish to access does not exist.
     @throw logic_error if the HDU block you wish to access neither contains a FITS BINARY nor a FITS ASCII table.
     */
    FITStable::FITStable(const std::shared_ptr<fitsfile>& _fits_,
                        const int& iHDU):ftbl_type(ttype::tbinary),hdu(FITShdu()),nrows_cache(0)
    {
        
        int tbl_status = 0;

        if(_fits_ == nullptr || _fits_.use_count() == 0)
        {
            tbl_status = FILE_NOT_OPENED;
            throw FITSexception(tbl_status,"FITStable","ctor","Input fitsfile pointer is null.");
        }

        int hdu_type = ANY_HDU;
        int fhdu_num = 0; 
        
        std::shared_ptr<fitsfile> fits;
        {
            CFITSIOGuard guard;
            fits = _fits_;
        }
        
        //Get current HDU position
        if(!fits_get_hdu_num(fits.get(), &fhdu_num))
            throw FITSexception(SEEK_ERROR, "FITStable","ctor ["+std::to_string(__LINE__)+"]");

        // Move to the desired HDU if it isn't the current HDU
        if(fhdu_num != iHDU)
        {
            if(fits_movabs_hdu(fits.get(), iHDU, &hdu_type, &tbl_status))
                throw FITSexception(tbl_status, "FITStable","ctor ["+std::to_string(__LINE__)+"]");
        }
        else
        {
            //Register current HDU type
            fits_get_hdu_type(fits.get(), &hdu_type, &tbl_status);

            if(tbl_status)
                throw FITSexception(tbl_status, "FITStable","ctor ["+std::to_string(__LINE__)+"]");
        }
        
        ttype* tt = const_cast<ttype*>(&ftbl_type);
        
        switch (hdu_type) {
            case ASCII_TBL:
                *tt = tascii;
                break;
            
            case BINARY_TBL:
                *tt = tbinary;
                break;
                
            default:
                *tt = timg;
                break;
        }
        
        //Check the HDU block i indeed a FITS table and register either it is a binary or an ASCII table
        if(ftbl_type != ttype::tascii &&
           ftbl_type != ttype::tbinary)
        {
            tbl_status = NOT_TABLE;
            throw FITSexception(tbl_status,"FITStable","ctor","Current HDU isn't a BINARY nor a ASCII FITS table. ["+std::to_string(__LINE__)+"]");
        }

        FITShdu tmp(fits);
        hdu.swap(tmp);

        if( !hdu.Exists("EXTNAME") || hdu.GetValueForKey("EXTNAME") == "NO NAME" )
        {
            hdu.ValueForKey("HDUBLKNO",static_cast<uint64_t>(iHDU));
        }

        load(fits,1);
    }
    
    
    /**
     @brief Constructor
     @details Construct DSL::FITStable instance from specific HDU block of a fitsfile.
     
     @param fits pointer to a fits file that is already opened.
     @param extname HDU block extension name  that contains the FITS table of interest.
     @throw invalid_argument if the fitsfile haven't been open properly. This may occurs if you failed to open the FITS file.
     @throw invalid_argument if the HDU block you wish to access does not exist.
     @throw logic_error if the HDU block you wish to access neither contains a FITS BINARY nor a FITS ASCII table.
     */
    FITStable::FITStable(const std::shared_ptr<fitsfile>& _fits_,
                         const std::string& extname):ftbl_type(ttype::tbinary),hdu(FITShdu()),nrows_cache(0)
    {
        
        int tbl_status = 0;

        if(_fits_ == nullptr || _fits_.use_count() == 0)
        {
            tbl_status = FILE_NOT_OPENED;
            throw FITSexception(tbl_status,"FITStable","ctor","Input fitsfile pointer is null.");
        }

        int hdu_type = ASCII_TBL;

        std::shared_ptr<fitsfile> fits;
        {
            CFITSIOGuard guard;
            fits = _fits_;
        }

        //Move to desired HDU block
        if(fits_movnam_hdu(fits.get(), hdu_type, const_cast<char*>(extname.c_str()), 0, &tbl_status))
        {
            tbl_status = 0;
            hdu_type = BINARY_TBL;
            if(fits_movnam_hdu(fits.get(), hdu_type, const_cast<char*>(extname.c_str()), 0, &tbl_status))
                throw FITSexception(tbl_status, "FITStable","ctor");

        }
        
        ttype* tt = const_cast<ttype*>(&ftbl_type);
        
        switch (hdu_type) {
            case ASCII_TBL:
                *tt = tascii;
                break;
                
            case BINARY_TBL:
                *tt = tbinary;
                break;
                
            default:
                *tt = timg;
                break;
        }
        
        //Check the HDU block i indeed a FITS table and register either it is a binary or an ASCII table
        if(*tt != ttype::tascii &&
           *tt != ttype::tbinary)
        {
            tbl_status = NOT_TABLE;
            throw FITSexception(tbl_status,"FITStable","ctor","Current HDU isn't a BINARY nor a ASCII FITS table.");
        }

        FITShdu tmp(fits);
        hdu.swap(tmp);
        
        load(fits,1);
    }
    /**
     * @brief destructor
     * @note C++11 : Take care to properly close the fitsfile if it isn't use anymore by other instance.
     * @note Non C++11 : the pointer to the fitsfile isn't freed and it is the responsibility to the user to close the file and free that pointer properly.
     **/
    FITStable::~FITStable()
    {
        for(columns_list::iterator n = fcolumns.begin(); n != fcolumns.end(); n++)
        {
            n->reset();
        }
        fcolumns.clear();
    }
    
#pragma endregion
#pragma region -- Load table

    /**
     @brief List all column in the fitsfile.
     @details Retrive column name and column datatype of all columns of the FITS table.
     */
    void FITStable::load(const std::shared_ptr<fitsfile>& fptr, const size_t & start)
    {
        std::shared_ptr<fitsfile> fits;
        {
            CFITSIOGuard guard;
            fits = fptr;
        }

        int tbl_status = 0;

        if(fits == nullptr || fits.use_count() == 0)
        {
            tbl_status = FILE_NOT_OPENED;
            throw FITSexception(tbl_status,"FITStable","load","Input fitsfile pointer is null.");
        }

        int ncols =0 ;

        if(ffgncl(fits.get(), &ncols, &tbl_status))
            throw FITSexception(tbl_status,"FITStable","getNcols");
        
        for(size_t n = 1; n <= static_cast<size_t>(ncols); n++)
        {
            fcolumns.push_back(readColumn(fits,n,start));
        }
    }

    /** 
     * @brief Read column metadata and data, in scalar or repeated form.
     * @param fptr Shared fitsfile.
     * @param n 1-based column index.
     * @param start 1-based first row.
     * @return Owned FITSform pointer (unique_ptr).
     */
    std::unique_ptr<FITSform> FITStable::readColumn(const std::shared_ptr<fitsfile>& _fptr_, const size_t& n, const size_t& start)
    {
        
        std::shared_ptr<fitsfile> fptr;
        {
            CFITSIOGuard guard;
            fptr = _fptr_;
        }

        int tbl_status = 0;

        if(fptr == nullptr || fptr.use_count() == 0)
        {
            tbl_status = FILE_NOT_OPENED;
            throw FITSexception(tbl_status,"FITStable","readColumn","Input fitsfile pointer is null.");
        }

        //1- Retrive column propertie for the desired column
        //1.1- Retrive column name

        char TFIELD[100];
        int colnum = 0;

        if(ffgcnn(fptr.get(), CASEINSEN, const_cast<char*>((std::to_string(n)).c_str()), TFIELD, &colnum, &tbl_status))
            throw FITSexception(tbl_status,"FITStable","readColumn");
        
        //1.2- Retrive column data type
        int data_type = 0;
        LONGLONG trepeat;
        LONGLONG twidth;

        if(ffeqtyll(fptr.get(), colnum, &data_type, &trepeat, &twidth, &tbl_status))
            throw FITSexception(tbl_status,"FITStable","readColumn");

        //1.3- Retrive other column properties
        long   tbcol    = 0;
        char   tunit   [100];
        char   ttype   [100];
        char   TFORM   [100];
        char   dataType[100];
        char   tdisp   [100];
        char   cnull   [100];
        double tscale   = 0;
        double tzero    = 0;
        long   tnull    = 0;
        long ttrepeat   = 0; 

        switch (ftbl_type)
        {
            case tascii:
                if(ffgacl(fptr.get(), colnum, ttype, &tbcol, tunit, TFORM, &tscale, &tzero, cnull, tdisp, &tbl_status))
                    throw FITSexception(tbl_status,"FITStable","listColumns");
                break;
                
            case tbinary:
                if(ffgbcl(fptr.get(), colnum, ttype, tunit, dataType, &ttrepeat, &tscale, &tzero, &tnull, tdisp, &tbl_status))
                    throw FITSexception(tbl_status,"FITStable","listColumns");
                break;
                
            default:
                throw FITSwarning("FITStable","listColumns","Current header neither a BINARY nor an ASCII table.");
                break;
        }

        //2- Create FITSform instance that embed all column properties
        if(trepeat <= 1)
        {
            switch(data_type)
            {
                case tsbyte:
                    {
                        FITScolumn<int8_t>* tform = new FITScolumn<int8_t>(std::string(TFIELD),static_cast<dtype>(data_type),tscale,tzero,std::string(tunit),n);
                        read<int8_t>(tform, fptr, start);
                        return std::unique_ptr<FITSform>(tform);
                    }
                
                case tbyte:
                    {
                        FITScolumn<uint8_t>* tform = new FITScolumn<uint8_t>(std::string(TFIELD),static_cast<dtype>(data_type),tscale,tzero,std::string(tunit),n);
                        read<uint8_t>(tform, fptr, start);
                        return std::unique_ptr<FITSform>(tform);
                    }
                
                case tshort:
                    {
                        FITScolumn<int16_t>* tform = new FITScolumn<int16_t>(std::string(TFIELD),static_cast<dtype>(data_type),tscale,tzero,std::string(tunit),n);
                        read<int16_t>(tform, fptr, start);
                        return std::unique_ptr<FITSform>(tform);
                    }
                    
                case tushort:
                    {
                        FITScolumn<uint16_t>* tform = new FITScolumn<uint16_t>(std::string(TFIELD),static_cast<dtype>(data_type),tscale,tzero,std::string(tunit),n);
                        read<uint16_t>(tform, fptr, start);
                        return std::unique_ptr<FITSform>(tform);
                    }
                    
                case tint:
                case tlong:
                    {
                        FITScolumn<int32_t>* tform = new FITScolumn<int32_t>(std::string(TFIELD),static_cast<dtype>(data_type),std::string(tunit),n);
                        read<int32_t>(tform, fptr, start);
                        return std::unique_ptr<FITSform>(tform);
                    }

                case tuint:
                case tulong:
                    {
                        FITScolumn<uint32_t>* tform = new FITScolumn<uint32_t>(std::string(TFIELD),static_cast<dtype>(data_type),tscale,tzero,std::string(tunit),n);
                        read<uint32_t>(tform, fptr, start);
                        return std::unique_ptr<FITSform>(tform);
                    }
                    
                case tlonglong:
                    {
                        FITScolumn<int64_t>* tform = new FITScolumn<int64_t>(std::string(TFIELD),static_cast<dtype>(data_type),tscale,tzero,std::string(tunit),n);
                        read<int64_t>(tform, fptr, start);
                        return std::unique_ptr<FITSform>(tform);
                    }
                
                case tulonglong:
                    {
                        FITScolumn<uint64_t>* tform = new FITScolumn<uint64_t>(std::string(TFIELD),static_cast<dtype>(data_type),tscale,tzero,std::string(tunit),n);
                        read<uint64_t>(tform, fptr, start);
                        return std::unique_ptr<FITSform>(tform);
                    }
                    
                case tfloat:
                    {
                        FITScolumn<float>* tform = new FITScolumn<float>(std::string(TFIELD),static_cast<dtype>(data_type),tscale,tzero,std::string(tunit),n);
                        read<float>(tform, fptr, start);
                        return std::unique_ptr<FITSform>(tform);
                    }
                    
                case tdouble:
                    {
                        FITScolumn<double>* tform = new FITScolumn<double>(std::string(TFIELD),static_cast<dtype>(data_type),tscale,tzero,std::string(tunit),n);
                        read<double>(tform, fptr, start);
                        return std::unique_ptr<FITSform>(tform);
                    }
                    
                case tstring:
                    {
                        FITScolumn<std::string>* tform = new FITScolumn<std::string>(std::string(TFIELD),static_cast<dtype>(data_type),0,twidth,tscale,tzero,std::string(tunit),n);
                        read<std::string>(tform, fptr, start);
                        return std::unique_ptr<FITSform>(tform);
                    }
                  
                case tbit:
                case tlogical:
                    {
                        FITScolumn<bool>* tform = new FITScolumn<bool>(std::string(TFIELD),static_cast<dtype>(data_type),std::string(tunit),n);
                        read<bool>(tform, fptr, start);
                        return std::unique_ptr<FITSform>(tform);
                    }
                    
                case tcplx:
                    {
                        FITScolumn<FITSform::complex>* tform = new FITScolumn<FITSform::complex>(std::string(TFIELD),static_cast<dtype>(data_type),tscale,tzero,std::string(tunit),n);
                        read<FITSform::complex>(tform, fptr, start);
                        return std::unique_ptr<FITSform>(tform);
                    }
                    
                case tdbcplx:
                    {
                        FITScolumn<FITSform::dblcomplex>* tform = new FITScolumn<FITSform::dblcomplex>(std::string(TFIELD),static_cast<dtype>(data_type),tscale,tzero,std::string(tunit),n);
                        read<FITSform::dblcomplex>(tform, fptr, start);
                        return std::unique_ptr<FITSform>(tform);
                    }
                    
                default:
                    break;
            }
        }
         else
        {
            switch(data_type)
            {
                case tsbyte:
                    {
                        FITScolumn< FITSform::int8Vector >* tform = new FITScolumn<FITSform::int8Vector>(std::string(TFIELD),static_cast<dtype>(data_type),trepeat,twidth,tscale,tzero,std::string(tunit),n);
                        readVector<int8_t>(tform, fptr, start);
                        return std::unique_ptr<FITSform>(tform);
                    }
                
                case tbyte:
                    {
                        FITScolumn< FITSform::uint8Vector >* tform = new FITScolumn<FITSform::uint8Vector>(std::string(TFIELD),static_cast<dtype>(data_type),trepeat,twidth,tscale,tzero,std::string(tunit),n);
                        readVector<uint8_t>(tform, fptr, start);
                        return std::unique_ptr<FITSform>(tform);
                    }
                
                case tshort:
                    {
                        FITScolumn< FITSform::int16Vector >* tform = new FITScolumn<FITSform::int16Vector>(std::string(TFIELD),static_cast<dtype>(data_type),trepeat,twidth,tscale,tzero,std::string(tunit),n);
                        readVector<int16_t>(tform, fptr, start);
                        return std::unique_ptr<FITSform>(tform);
                    }
                
                case tushort:
                    {
                        FITScolumn< FITSform::uint16Vector >* tform = new FITScolumn<FITSform::uint16Vector>(std::string(TFIELD),static_cast<dtype>(data_type),trepeat,twidth,tscale,tzero,std::string(tunit),n);
                        readVector<uint16_t>(tform, fptr, start);
                        return std::unique_ptr<FITSform>(tform);
                    }
                
                case tint:
                case tlong:
                    {
                        FITScolumn< FITSform::int32Vector >* tform = new FITScolumn<FITSform::int32Vector>(std::string(TFIELD),static_cast<dtype>(data_type),trepeat,twidth,tscale,tzero,std::string(tunit),n);
                        readVector<int32_t>(tform, fptr, start);
                        return std::unique_ptr<FITSform>(tform);
                    }
                
                case tuint:
                case tulong:
                    {
                        FITScolumn< FITSform::uint32Vector >* tform = new FITScolumn<FITSform::uint32Vector>(std::string(TFIELD),static_cast<dtype>(data_type),trepeat,twidth,tscale,tzero,std::string(tunit),n);
                        readVector<uint32_t>(tform, fptr, start);
                        return std::unique_ptr<FITSform>(tform);
                    }
                    
                case tlonglong:
                    {
                        FITScolumn< FITSform::int64Vector >* tform = new FITScolumn<FITSform::int64Vector>(std::string(TFIELD),static_cast<dtype>(data_type),trepeat,twidth,tscale,tzero,std::string(tunit),n);
                        readVector<int64_t>(tform, fptr, start);
                        return std::unique_ptr<FITSform>(tform);
                    }
                    
                case tulonglong:
                    {
                        FITScolumn< FITSform::uint64Vector >* tform = new FITScolumn<FITSform::uint64Vector>(std::string(TFIELD),static_cast<dtype>(data_type),trepeat,twidth,tscale,tzero,std::string(tunit),n);
                        readVector<uint64_t>(tform, fptr, start);
                        return std::unique_ptr<FITSform>(tform);
                    }
                    
                case tfloat:
                    {
                        FITScolumn< FITSform::floatVector >* tform = new FITScolumn<FITSform::floatVector>(std::string(TFIELD),static_cast<dtype>(data_type),trepeat,twidth,tscale,tzero,std::string(tunit),n);
                        readVector<float>(tform, fptr, start);
                        return std::unique_ptr<FITSform>(tform);
                    }
                    
                case tdouble:
                    {
                        FITScolumn< FITSform::doubleVector >* tform = new FITScolumn<FITSform::doubleVector>(std::string(TFIELD),static_cast<dtype>(data_type),trepeat,twidth,tscale,tzero,std::string(tunit),n);
                        readVector<double>(tform, fptr, start);
                        return std::unique_ptr<FITSform>(tform);
                    }
                    
                case tstring:
                    {
                        if(trepeat / twidth <= 1)
                        {
                            FITScolumn< std::string >* tform = new FITScolumn<std::string>(std::string(TFIELD),static_cast<dtype>(data_type),0,twidth,tscale,tzero,std::string(tunit),n);
                            read<std::string>(tform, fptr, start);
                            return std::unique_ptr<FITSform>(tform);
                        }
                        else
                        {
                            FITScolumn< FITSform::stringVector >* tform = new FITScolumn<FITSform::stringVector>(std::string(TFIELD),static_cast<dtype>(data_type),trepeat/twidth,twidth,tscale,tzero,std::string(tunit),n);
                            readVector<std::string>(tform, fptr, start);
                            return std::unique_ptr<FITSform>(tform);
                        }
                    }
                  
                case tbit:
                case tlogical:
                    {
                        FITScolumn< FITSform::boolVector >* tform = new FITScolumn<FITSform::boolVector>(std::string(TFIELD),static_cast<dtype>(data_type),trepeat,twidth,tscale,tzero,std::string(tunit),n);
                        readVector<bool>(tform, fptr, start);
                        return std::unique_ptr<FITSform>(tform);
                    }
                    
                case tcplx:
                    {
                        FITScolumn< FITSform::complexVector >* tform = new FITScolumn<FITSform::complexVector>(std::string(TFIELD),static_cast<dtype>(data_type),trepeat,twidth,tscale,tzero,std::string(tunit),n);
                        readVector<FITSform::complex>(tform, fptr, start);
                        return std::unique_ptr<FITSform>(tform);
                    }
                    
                case tdbcplx:
                    {
                        FITScolumn< FITSform::dblcomplexVector >* tform = new FITScolumn<FITSform::dblcomplexVector>(std::string(TFIELD),static_cast<dtype>(data_type),trepeat,twidth,tscale,tzero,std::string(tunit),n);
                        readVector<FITSform::dblcomplex>(tform, fptr, start);
                        return std::unique_ptr<FITSform>(tform);
                    }
                    
                default:
                    break;
            }
        }
        
        return nullptr;
    }
#pragma endregion

#pragma region -- Selecting rows from a string expression
    namespace
    {
        /**
         * @brief Parser behind FITStable::where(); evaluates the expression as it reads it.
         * @details Each condition selects its rows straight away and the set operators
         *          combine the results, so no syntax tree outlives the call.
         */
        class FilterExpression
        {
            enum class TokenKind { Text, Symbol };

            struct Token
            {
                std::string text;
                TokenKind   kind;
            };

            const FITStable&   table_;
            const std::string& expr_;
            std::vector<Token> tokens_;
            size_t             pos_ = 0;

            [[noreturn]] void fail(const std::string& reason) const
            {
                throw std::invalid_argument("FITStable::where: " + reason + " in filter expression '" + expr_ + "'");
            }

            /**
             * @brief Split the expression into text and symbol tokens.
             * @details A quoted value is one Text token whatever it holds, which is what
             *          keeps '&&' or '(' inside a name from being read as syntax.
             */
            void tokenize()
            {
                std::string word;

                const auto flushWord = [&]()
                {
                    if(!word.empty())
                    {
                        tokens_.push_back({word, TokenKind::Text});
                        word.clear();
                    }
                };

                for(size_t i = 0; i < expr_.size(); ++i)
                {
                    const char c = expr_[i];

                    if(std::isspace(static_cast<unsigned char>(c)))
                    {
                        flushWord();
                        continue;
                    }

                    if(c == '\'' || c == '"')
                    {
                        flushWord();
                        const size_t close = expr_.find(c, i + 1);
                        if(close == std::string::npos)
                            fail("unterminated quote");

                        tokens_.push_back({expr_.substr(i + 1, close - i - 1), TokenKind::Text});
                        i = close;
                        continue;
                    }

                    // Two-character symbols come first: the '=' of "=~" must not
                    // be taken for the single '=' accepted as "==".
                    const std::string pair = expr_.substr(i, 2);
                    if(pair == "==" || pair == "!=" || pair == "<=" || pair == ">=" ||
                       pair == "=~" || pair == "!~" || pair == "&&" || pair == "||")
                    {
                        flushWord();
                        tokens_.push_back({pair, TokenKind::Symbol});
                        ++i;
                    }
                    else if(c == '=')
                    {
                        flushWord();
                        tokens_.push_back({"==", TokenKind::Symbol});
                    }
                    else if(c == '<' || c == '>' || c == '(' || c == ')')
                    {
                        flushWord();
                        tokens_.push_back({std::string(1, c), TokenKind::Symbol});
                    }
                    else
                        word += c;
                }

                flushWord();

                if(tokens_.empty())
                    fail("nothing to evaluate");
            }

            bool atSymbol(const char* symbol) const
            {
                return pos_ < tokens_.size() && tokens_[pos_].kind == TokenKind::Symbol && tokens_[pos_].text == symbol;
            }

            RowSet evaluateOr()
            {
                RowSet result = evaluateAnd();
                while(atSymbol("||"))
                {
                    ++pos_;
                    result = result || evaluateAnd();
                }
                return result;
            }

            RowSet evaluateAnd()
            {
                RowSet result = evaluateCondition();
                while(atSymbol("&&"))
                {
                    ++pos_;
                    result = result && evaluateCondition();
                }
                return result;
            }

            RowSet evaluateCondition()
            {
                // A parenthesised group is a condition in its own right: recursing
                // into evaluateOr() is what lets it override the && > || precedence.
                if(atSymbol("("))
                {
                    ++pos_;
                    RowSet grouped = evaluateOr();
                    if(!atSymbol(")"))
                        fail("missing closing ')'");
                    ++pos_;
                    return grouped;
                }

                if(pos_ >= tokens_.size())
                    fail("unexpected end");

                const Token& column = tokens_[pos_++];
                if(column.kind != TokenKind::Text)
                    fail("expected a column name but found '" + column.text + "'");

                if(pos_ >= tokens_.size())
                    fail("missing operator after column '" + column.text + "'");

                const Token& op = tokens_[pos_++];
                const bool isComparison = op.kind == TokenKind::Symbol &&
                                          (op.text == "==" || op.text == "!=" || op.text == "<" || op.text == "<=" ||
                                           op.text == ">"  || op.text == ">=" || op.text == "=~" || op.text == "!~");
                if(!isComparison)
                    fail("expected a comparison operator after column '" + column.text + "' but found '" + op.text + "'");

                if(pos_ >= tokens_.size())
                    fail("missing value after operator '" + op.text + "'");

                const Token& value = tokens_[pos_++];
                if(value.kind != TokenKind::Text)
                    fail("expected a value after operator '" + op.text + "' but found '" + value.text + "' (quote it if it is the value)");

                return applyToColumn(column.text, op.text, value.text);
            }

            /** @brief Column name and stored type, as quoted in error messages. */
            std::string describeColumn(const std::string& column) const
            {
                return "column '" + column + "' (" + FITSform::getDataType(table_.getColumn(column)->getType()) + ")";
            }

            RowSet applyToColumn(const std::string& column, const std::string& op, const std::string& value)
            {
                std::type_index payload = std::type_index(typeid(void));
                try
                {
                    payload = table_.getColumn(column)->payloadType();
                }
                catch(const std::out_of_range&)
                {
                    fail("column '" + column + "' does not exist");
                }

                if(payload == std::type_index(typeid(double)))
                    return applyCondition<double>(column, op, value);
                else if(payload == std::type_index(typeid(float)))
                    return applyCondition<float>(column, op, value);
                else if(payload == std::type_index(typeid(int8_t)))
                    return applyCondition<int8_t>(column, op, value);
                else if(payload == std::type_index(typeid(uint8_t)))
                    return applyCondition<uint8_t>(column, op, value);
                else if(payload == std::type_index(typeid(int16_t)))
                    return applyCondition<int16_t>(column, op, value);
                else if(payload == std::type_index(typeid(uint16_t)))
                    return applyCondition<uint16_t>(column, op, value);
                else if(payload == std::type_index(typeid(int32_t)))
                    return applyCondition<int32_t>(column, op, value);
                else if(payload == std::type_index(typeid(uint32_t)))
                    return applyCondition<uint32_t>(column, op, value);
                else if(payload == std::type_index(typeid(int64_t)))
                    return applyCondition<int64_t>(column, op, value);
                else if(payload == std::type_index(typeid(uint64_t)))
                    return applyCondition<uint64_t>(column, op, value);
                else if(payload == std::type_index(typeid(std::string)))
                    return applyCondition<std::string>(column, op, value);
                else if(payload == std::type_index(typeid(bool)))
                    return applyCondition<bool>(column, op, value);
                else if(payload == std::type_index(typeid(void)))
                    return RowSet(); // No storage means no row to match.

                fail(describeColumn(column) + " can't be filtered: only scalar, non-complex columns can");
            }

            template<typename T>
            RowSet applyCondition(const std::string& column, const std::string& op, const std::string& value)
            {
                // Wildcards are a string affair: a pattern means nothing against a
                // number, and quietly falling back to == would filter on something
                // other than what was asked for.
                if(op == "=~" || op == "!~")
                {
                    if constexpr(std::is_same_v<T, std::string>)
                    {
                        const bool negated = (op == "!~");

                        return table_.select<std::string>(column)
                                     .custom([&value, negated](const std::string& cell)
                                             { return globMatch(cell, value) != negated; })
                                     .build();
                    }
                    else
                    {
                        fail("operator '" + op + "' matches a wildcard pattern, so it needs a string column, not "
                             + describeColumn(column));
                    }
                }

                if constexpr(std::is_same_v<T, bool>)
                {
                    if(op != "==" && op != "!=")
                        fail("operator '" + op + "' has no meaning on logical " + describeColumn(column));
                }

                const T target = parseValue<T>(column, value);

                RowSetBuilder<T> rows = table_.select<T>(column);

                if(op == "==")
                    rows.eq(target);
                else if(op == "!=")
                    rows.ne(target);
                else if(op == "<")
                    rows.lt(target);
                else if(op == "<=")
                    rows.le(target);
                else if(op == ">")
                    rows.gt(target);
                else
                    rows.ge(target);

                return rows.build();
            }

            /**
             * @brief Read a value as the column's stored type.
             * @details The whole text has to fit that type: rounding "1.5" or wrapping
             *          "70000" to a short would select rows nobody asked for.
             */
            template<typename T>
            T parseValue(const std::string& column, const std::string& value) const
            {
                if constexpr(std::is_same_v<T, std::string>)
                {
                    return value;
                }
                else if constexpr(std::is_same_v<T, bool>)
                {
                    std::string lower = value;
                    std::transform(lower.begin(), lower.end(), lower.begin(),
                                   [](unsigned char c){ return static_cast<char>(std::tolower(c)); });

                    if(lower == "t" || lower == "true" || lower == "1")
                        return true;
                    if(lower == "f" || lower == "false" || lower == "0")
                        return false;

                    fail("value '" + value + "' is not a logical (T/F/true/false/1/0) for " + describeColumn(column));
                }
                else if constexpr(std::is_floating_point_v<T>)
                {
                    T parsed{};

                    try
                    {
                        parsed = parseWholeReal<T>(value);
                    }
                    catch(const std::out_of_range&)
                    {
                        fail("value '" + value + "' is out of range for " + describeColumn(column));
                    }
                    catch(const std::invalid_argument&)
                    {
                        fail("value '" + value + "' is not a valid number for " + describeColumn(column));
                    }

                    // Comparing with NaN or infinity selects nothing useful, so it's more
                    // likely a mistyped value than a request.
                    if(!std::isfinite(parsed))
                        fail("value '" + value + "' is not a valid number for " + describeColumn(column));

                    return parsed;
                }
                else
                {
                    try
                    {
                        return parseInteger<T>(value);
                    }
                    catch(const std::out_of_range&)
                    {
                        fail("value '" + value + "' is out of range for " + describeColumn(column));
                    }
                    catch(const std::invalid_argument&)
                    {
                        fail("value '" + value + "' is not a valid integer for " + describeColumn(column));
                    }
                }
            }

            /**
             * @brief Shell-style wildcard match.
             * @details '*' stands for any run of characters (possibly empty), '?' for exactly
             *          one, and every other character for itself. Case-sensitive, like ==.
             *          Iterative, backtracking on the last '*' rather than recursing: the
             *          recursive form costs exponential time on patterns like "*a*a*a*b",
             *          and this runs once per row.
             */
            static bool globMatch(const std::string& text, const std::string& pattern)
            {
                size_t t = 0;
                size_t p = 0;
                size_t starPos  = std::string::npos; // pattern index of the last '*' met
                size_t starText = 0;                 // how much text that '*' had swallowed

                while(t < text.size())
                {
                    if(p < pattern.size() && (pattern[p] == '?' || pattern[p] == text[t]))
                    {
                        ++t;
                        ++p;
                    }
                    else if(p < pattern.size() && pattern[p] == '*')
                    {
                        starPos  = p++;
                        starText = t;
                    }
                    else if(starPos != std::string::npos)
                    {
                        // Dead end: hand the last '*' one more character and retry.
                        p = starPos + 1;
                        t = ++starText;
                    }
                    else
                        return false;
                }

                // Trailing '*'s still match the (empty) rest of the text.
                while(p < pattern.size() && pattern[p] == '*')
                    ++p;

                return p == pattern.size();
            }

        public:
            FilterExpression(const FITStable& table, const std::string& expr)
                : table_(table), expr_(expr)
            {
                tokenize();
            }

            RowSet evaluate()
            {
                RowSet rows = evaluateOr();

                // A token left over here means the expression was not fully parsed
                // (e.g. an unbalanced ')'); silently dropping it would filter on
                // less than the user asked for.
                if(pos_ < tokens_.size())
                    fail("unexpected '" + tokens_[pos_].text + "'");

                return rows;
            }
        };
    }

    /**
     * @brief Select rows from a filter expression given as a string.
     * @param expression Filter expression; see the declaration for its grammar.
     * @return Matching rows; every row if the expression is empty.
     * @throws std::invalid_argument if the expression can't be applied to this table.
     */
    RowSet FITStable::where(const std::string& expression) const
    {
        if(expression.empty())
        {
            std::vector<size_t> allRows(nrows());
            std::iota(allRows.begin(), allRows.end(), 0);
            return RowSet(std::move(allRows));
        }

        return FilterExpression(*this, expression).evaluate();
    }
#pragma endregion

#pragma region -- Computing a column from a string expression
    namespace
    {
        /**
         * @brief Parser behind FITStable::computeColumn(); evaluates the definition as it reads it.
         * @details Each operand is read as doubles and each operator combines them straight
         *          away, reusing one of its operands' buffer, so no syntax tree outlives the call.
         */
        class ColumnExpression
        {
            enum class TokenKind { Number, Name, QuotedName, Symbol };

            struct Token
            {
                std::string text;
                TokenKind   kind;
                double      number;
            };

            /// All rows of an operand, flattened row after row.
            struct Value
            {
                std::vector<double> re;
                std::vector<double> im;           ///< Only filled for a complex value.
                size_t              elements = 0; ///< Per row; 0 for a constant, which holds a single value.
            };

            const FITStable&   table_;
            const std::string& expr_;
            const size_t       rows_;
            std::vector<Token> tokens_;
            size_t             pos_ = 0;

            [[noreturn]] void fail(const std::string& reason) const
            {
                throw std::invalid_argument("FITStable::computeColumn: " + reason + " in column definition '" + expr_ + "'");
            }

            void tokenize()
            {
                for(size_t i = 0; i < expr_.size(); ++i)
                {
                    const char c = expr_[i];
                    const unsigned char uc = static_cast<unsigned char>(c);

                    if(std::isspace(uc))
                        continue;

                    if(c == '\'' || c == '"')
                    {
                        const size_t close = expr_.find(c, i + 1);
                        if(close == std::string::npos)
                            fail("unterminated quote");

                        tokens_.push_back({expr_.substr(i + 1, close - i - 1), TokenKind::QuotedName, 0.0});
                        i = close;
                    }
                    else if(std::isdigit(uc) || (c == '.' && i + 1 < expr_.size() && std::isdigit(static_cast<unsigned char>(expr_[i + 1]))))
                    {
                        size_t consumed = 0;
                        double number = 0.0;
                        try
                        {
                            number = parseDouble(expr_.substr(i), &consumed);
                        }
                        catch(const std::exception&)
                        {
                            fail("unreadable number at '" + expr_.substr(i) + "'");
                        }
                        tokens_.push_back({expr_.substr(i, consumed), TokenKind::Number, number});
                        i += consumed - 1;
                    }
                    else if(std::isalpha(uc) || c == '_')
                    {
                        size_t end = i + 1;
                        while(end < expr_.size() && (std::isalnum(static_cast<unsigned char>(expr_[end])) || expr_[end] == '_' || expr_[end] == '.'))
                            ++end;

                        tokens_.push_back({expr_.substr(i, end - i), TokenKind::Name, 0.0});
                        i = end - 1;
                    }
                    else if(std::string("+-*/^(),=").find(c) != std::string::npos)
                    {
                        tokens_.push_back({std::string(1, c), TokenKind::Symbol, 0.0});
                    }
                    else
                    {
                        fail("unexpected character '" + std::string(1, c) + "' (a column name holding it must be quoted)");
                    }
                }
            }

            bool atSymbol(const char* symbol) const
            {
                return pos_ < tokens_.size() && tokens_[pos_].kind == TokenKind::Symbol && tokens_[pos_].text == symbol;
            }

            void expectSymbol(const char* symbol)
            {
                if(!atSymbol(symbol))
                    fail("expected '" + std::string(symbol) + "'" + (pos_ < tokens_.size() ? " before '" + tokens_[pos_].text + "'" : " at the end"));
                ++pos_;
            }

            bool columnExists(const std::string& name) const
            {
                try
                {
                    table_.getColumn(name);
                    return true;
                }
                catch(const std::out_of_range&)
                {
                    return false;
                }
            }

            template<typename T>
            bool readReal(const FITSform& col, Value& out) const
            {
                const std::type_index payload = col.payloadType();
                if(payload == std::type_index(typeid(T)))
                {
                    const auto& values = col.values<T>();
                    out.re.assign(values.begin(), values.end());
                    out.elements = 1;
                    return true;
                }
                if(payload == std::type_index(typeid(std::vector<T>)))
                {
                    out.elements = static_cast<size_t>(std::max<int64_t>(col.getNelem(), 1));
                    out.re.reserve(rows_ * out.elements);
                    for(const auto& cell : col.values<std::vector<T>>())
                    {
                        if(cell.size() != out.elements)
                            fail("column '" + col.getName() + "' has rows of different lengths");
                        out.re.insert(out.re.end(), cell.begin(), cell.end());
                    }
                    return true;
                }
                return false;
            }

            template<typename T>
            bool readComplex(const FITSform& col, Value& out) const
            {
                const std::type_index payload = col.payloadType();
                if(payload == std::type_index(typeid(std::pair<T, T>)))
                {
                    const auto& values = col.values<std::pair<T, T>>();
                    out.re.reserve(values.size());
                    out.im.reserve(values.size());
                    for(const auto& z : values)
                    {
                        out.re.push_back(static_cast<double>(z.first));
                        out.im.push_back(static_cast<double>(z.second));
                    }
                    out.elements = 1;
                    return true;
                }
                if(payload == std::type_index(typeid(std::vector<std::pair<T, T>>)))
                {
                    out.elements = static_cast<size_t>(std::max<int64_t>(col.getNelem(), 1));
                    out.re.reserve(rows_ * out.elements);
                    out.im.reserve(rows_ * out.elements);
                    for(const auto& cell : col.values<std::vector<std::pair<T, T>>>())
                    {
                        if(cell.size() != out.elements)
                            fail("column '" + col.getName() + "' has rows of different lengths");
                        for(const auto& z : cell)
                        {
                            out.re.push_back(static_cast<double>(z.first));
                            out.im.push_back(static_cast<double>(z.second));
                        }
                    }
                    return true;
                }
                return false;
            }

            Value readColumn(const std::string& name) const
            {
                if(!columnExists(name))
                    fail("column '" + name + "' does not exist");

                const FITSform& col = *table_.getColumn(name);
                if(col.size() != rows_)
                    fail("column '" + name + "' doesn't have as many rows as the table");

                Value value;
                if(readReal<double>(col, value)  || readReal<float>(col, value)    ||
                   readReal<int8_t>(col, value)  || readReal<uint8_t>(col, value)  ||
                   readReal<int16_t>(col, value) || readReal<uint16_t>(col, value) ||
                   readReal<int32_t>(col, value) || readReal<uint32_t>(col, value) ||
                   readReal<int64_t>(col, value) || readReal<uint64_t>(col, value) ||
                   readComplex<float>(col, value) || readComplex<double>(col, value))
                    return value;

                fail("column '" + name + "' isn't numeric: string, logical and bit columns can't be computed with");
            }

            void requireReal(const Value& value, const std::string& use) const
            {
                if(!value.im.empty())
                    fail("a complex value can't be used in " + use + ": take its real(), img(), abs() or arg() first");
            }

            /// Applies a two-operand function, element by element, writing into one operand's buffer.
            template<typename Op>
            Value applyBinary(Value a, Value b, Op op, const std::string& use) const
            {
                requireReal(a, use);
                requireReal(b, use);

                if(a.elements == b.elements)
                {
                    for(size_t i = 0; i < a.re.size(); ++i)
                        a.re[i] = op(a.re[i], b.re[i]);
                    return a;
                }
                if(b.elements == 0)
                {
                    for(double& v : a.re)
                        v = op(v, b.re[0]);
                    return a;
                }
                if(a.elements == 0)
                {
                    for(double& v : b.re)
                        v = op(a.re[0], v);
                    return b;
                }
                if(a.elements == 1)
                {
                    for(size_t row = 0; row < rows_; ++row)
                        for(size_t e = 0; e < b.elements; ++e)
                            b.re[row * b.elements + e] = op(a.re[row], b.re[row * b.elements + e]);
                    return b;
                }
                if(b.elements == 1)
                {
                    for(size_t row = 0; row < rows_; ++row)
                        for(size_t e = 0; e < a.elements; ++e)
                            a.re[row * a.elements + e] = op(a.re[row * a.elements + e], b.re[row]);
                    return a;
                }
                fail("vectors of " + std::to_string(a.elements) + " and " + std::to_string(b.elements) + " elements can't be combined");
            }

            Value applyReal(Value value, double (*fn)(double), const std::string& use) const
            {
                requireReal(value, use);
                for(double& v : value.re)
                    v = fn(v);
                return value;
            }

            /// real(), img(), abs() and arg(), the only functions taking a complex value.
            Value applyComplexPart(const std::string& name, Value value) const
            {
                const bool isComplex = !value.im.empty();

                if(name == "real")
                {
                }
                else if(name == "abs")
                {
                    for(size_t i = 0; i < value.re.size(); ++i)
                        value.re[i] = isComplex ? std::hypot(value.re[i], value.im[i]) : std::fabs(value.re[i]);
                }
                else if(name == "arg")
                {
                    for(size_t i = 0; i < value.re.size(); ++i)
                        value.re[i] = std::atan2(isComplex ? value.im[i] : 0.0, value.re[i]);
                }
                else if(isComplex)
                {
                    value.re = std::move(value.im);
                }
                else
                {
                    std::fill(value.re.begin(), value.re.end(), 0.0);
                }

                value.im.clear();
                return value;
            }

            Value callFunction(const std::string& name)
            {
                expectSymbol("(");
                std::vector<Value> args;
                args.push_back(evaluateSum());
                while(atSymbol(","))
                {
                    ++pos_;
                    args.push_back(evaluateSum());
                }
                expectSymbol(")");

                const auto requireArgs = [&](size_t count)
                {
                    if(args.size() != count)
                        fail("function '" + name + "' takes " + std::to_string(count) + " argument(s), not " + std::to_string(args.size()));
                };

                if(name == "real" || name == "img" || name == "imag" || name == "abs" || name == "arg")
                {
                    requireArgs(1);
                    return applyComplexPart(name == "imag" ? "img" : name, std::move(args[0]));
                }
                if(name == "pow")
                {
                    requireArgs(2);
                    return applyBinary(std::move(args[0]), std::move(args[1]),
                                       [](double a, double b) { return std::pow(a, b); }, "pow()");
                }

                static const struct { const char* name; double (*fn)(double); } functions[] = {
                    {"sqrt",  [](double v) { return std::sqrt(v);  }},
                    {"exp",   [](double v) { return std::exp(v);   }},
                    {"log",   [](double v) { return std::log(v);   }},
                    {"log10", [](double v) { return std::log10(v); }},
                    {"sin",   [](double v) { return std::sin(v);   }},
                    {"cos",   [](double v) { return std::cos(v);   }},
                    {"tan",   [](double v) { return std::tan(v);   }},
                    {"asin",  [](double v) { return std::asin(v);  }},
                    {"acos",  [](double v) { return std::acos(v);  }},
                    {"atan",  [](double v) { return std::atan(v);  }},
                };

                for(const auto& function : functions)
                {
                    if(name == function.name)
                    {
                        requireArgs(1);
                        return applyReal(std::move(args[0]), function.fn, name + "()");
                    }
                }

                fail("unknown function '" + name + "'");
            }

            Value evaluatePrimary()
            {
                if(pos_ >= tokens_.size())
                    fail("unexpected end of expression");

                const Token token = tokens_[pos_];
                ++pos_;

                switch(token.kind)
                {
                    case TokenKind::Number:
                    {
                        Value value;
                        value.re.push_back(token.number);
                        return value;
                    }
                    case TokenKind::QuotedName:
                        return readColumn(token.text);

                    case TokenKind::Name:
                        return atSymbol("(") ? callFunction(token.text) : readColumn(token.text);

                    case TokenKind::Symbol:
                        if(token.text == "(")
                        {
                            Value grouped = evaluateSum();
                            expectSymbol(")");
                            return grouped;
                        }
                        break;
                }

                fail("unexpected '" + token.text + "'");
            }

            // '^' binds tighter than a leading '-' on its left, and groups to the right:
            // -a^2 is -(a^2), a^b^c is a^(b^c), and a^-1 is allowed.
            Value evaluatePower()
            {
                Value base = evaluatePrimary();
                if(!atSymbol("^"))
                    return base;

                ++pos_;
                return applyBinary(std::move(base), evaluateUnary(),
                                   [](double a, double b) { return std::pow(a, b); }, "'^'");
            }

            Value evaluateUnary()
            {
                if(atSymbol("+"))
                {
                    ++pos_;
                    return evaluateUnary();
                }
                if(atSymbol("-"))
                {
                    ++pos_;
                    return applyReal(evaluateUnary(), [](double v) { return -v; }, "'-'");
                }
                return evaluatePower();
            }

            Value evaluateProduct()
            {
                Value result = evaluateUnary();
                while(atSymbol("*") || atSymbol("/"))
                {
                    const bool multiply = atSymbol("*");
                    ++pos_;
                    Value right = evaluateUnary();
                    result = multiply
                        ? applyBinary(std::move(result), std::move(right), [](double a, double b) { return a * b; }, "'*'")
                        : applyBinary(std::move(result), std::move(right), [](double a, double b) { return a / b; }, "'/'");
                }
                return result;
            }

            Value evaluateSum()
            {
                Value result = evaluateProduct();
                while(atSymbol("+") || atSymbol("-"))
                {
                    const bool add = atSymbol("+");
                    ++pos_;
                    Value right = evaluateProduct();
                    result = add
                        ? applyBinary(std::move(result), std::move(right), [](double a, double b) { return a + b; }, "'+'")
                        : applyBinary(std::move(result), std::move(right), [](double a, double b) { return a - b; }, "'-'");
                }
                return result;
            }

        public:
            ColumnExpression(const FITStable& table, const std::string& definition)
                : table_(table), expr_(definition), rows_(table.nrows())
            {
                tokenize();
            }

            /// Name and flattened values of the new column.
            struct Result
            {
                std::string         name;
                std::vector<double> values;
                size_t              elements;
            };

            Result evaluate()
            {
                if(tokens_.size() < 2 ||
                   (tokens_[0].kind != TokenKind::Name && tokens_[0].kind != TokenKind::QuotedName) ||
                   tokens_[1].kind != TokenKind::Symbol || tokens_[1].text != "=")
                    fail("expected NAME = expression");

                const std::string name = tokens_[0].text;
                if(name.empty())
                    fail("the new column has no name");
                if(columnExists(name))
                    fail("column '" + name + "' already exists");

                pos_ = 2;
                Value value = evaluateSum();
                if(pos_ != tokens_.size())
                    fail("unexpected '" + tokens_[pos_].text + "'");

                requireReal(value, "a new column");

                if(value.elements == 0) // A constant: the same value on every row.
                {
                    const double constant = value.re[0]; // assign() can't take a reference into its own vector
                    value.re.assign(rows_, constant);
                    value.elements = 1;
                }

                return {name, std::move(value.re), value.elements};
            }
        };
    }

    /**
     * @brief Add a column computed from the other columns, in memory only.
     * @param definition Column definition; see the declaration for its grammar.
     * @return The new column.
     * @throws std::invalid_argument if the definition can't be applied to this table.
     */
    const FITSform& FITStable::computeColumn(const std::string& definition)
    {
        ColumnExpression::Result result = ColumnExpression(*this, definition).evaluate();

        const size_t position = fcolumns.size() + 1;

        if(result.elements == 1)
        {
            auto col = std::make_unique<FITScolumn<double>>(result.name, tdouble,
                int64_t(1), static_cast<int64_t>(sizeof(double)), "", position);
            col->values<double>() = std::move(result.values);
            fcolumns.push_back(std::move(col));
        }
        else
        {
            auto col = std::make_unique<FITScolumn<FITSform::doubleVector>>(result.name, tdouble,
                static_cast<int64_t>(result.elements), static_cast<int64_t>(sizeof(double)), "", position);

            auto& cells = col->values<FITSform::doubleVector>();
            cells.resize(result.values.size() / result.elements);
            for(size_t row = 0; row < cells.size(); ++row)
            {
                const auto first = result.values.begin() + static_cast<std::ptrdiff_t>(row * result.elements);
                cells[row].assign(first, first + static_cast<std::ptrdiff_t>(result.elements));
            }
            fcolumns.push_back(std::move(col));
        }

        return *fcolumns.back();
    }
#pragma endregion

#pragma region -- Accessing data from column
    /**
     * @brief Access a specific column by its name.
     * @param cname Column name.
     * @return Const unique_ptr reference to descriptor.
     * @throws std::out_of_range if not found.
     */
    const std::unique_ptr<FITSform>& FITStable::getColumn(const std::string& cname) const
    {
        columns_list::const_iterator it = findColumnByName_const(cname);
        if(it == fcolumns.cend())
            throw std::out_of_range("FITStable::getColumn: Column '" + cname + "' does not exist in the FITS table.");
        return (*it);
    }

    /**
     @brief Access a specific column by its name.
     @details Retrive a specific column from the FITS table by providing its name.

     @param cname The name of the column to access
     @return A pointer to the requested column
     @throw out_of_range if the requested column name does not exist in the FITS table.
     */
    const std::unique_ptr<FITSform>& FITStable::getColumn(const size_t& cindex) const
    {
        for(columns_list::const_iterator n = fcolumns.cbegin(); n != fcolumns.cend(); n++)
        {
            if((*n)->getPosition() == cindex)
                return (*n);
        }
        
        throw std::out_of_range("FITStable::getColumn: Column @ '"+std::to_string(cindex)+"' does not exist in the FITS table.");
    }

#pragma endregion

#pragma region -- Properties
    
    /**
     @brief Get the number of rows.
     @return The number of rows in each columns
     */
    size_t FITStable::nrows() const
    {
        if(fcolumns.empty()) return 0;

        // Compute locally to keep read-only iteration thread-safe.
        // (nrows_cache is updated by read/write/mutation paths; keeping nrows()
        // free of writes avoids data races when multiple threads iterate.)
        size_t maxRows = 0;
        for(columns_list::const_iterator n = fcolumns.cbegin(); n != fcolumns.cend(); ++n)
        {
            maxRows = (maxRows < n->get()->size()) ? n->get()->size() : maxRows;
        }
        return maxRows;
    }

    /**
     @brief Get the number of rows.
     @return The number of rows in each columns
     */
    size_t FITStable::ncols() const
    {
        if(fcolumns.empty()) return 0;
        return fcolumns.size();
    }
    
    /**
     @brief List all column.
     @details Retrive column name and column datatype of all columns of the FITS table.
     @return The list of column with their index, name and embeded datatype.
     */
    const FITStable::clist FITStable::listColumns() const
    {      
        std::vector< std::vector<std::string> > list;
        for(columns_list::const_iterator n = fcolumns.cbegin(); n != fcolumns.cend(); n++)
        {
            std::vector<std::string> tform({n->get()->getName(),n->get()->getTTYPE(),n->get()->getUnit()});
            list.push_back(tform);
        }
        
        return list;
    }
    
#pragma endregion

#pragma region -- Inserting/Updating data to column
#pragma endregion
#pragma region 1- Inseting new column
    
    
    /**
     @brief Append a new column into the FITS file
     @details Create a new empty column into the Fits file. If the column already exist, the column will not be created.

     @param cname The name of the new collumn
     @param dataType The datatype of the new column
     */
    void FITStable::InsertColumn(const std::string& cname, const dtype& type, const std::string& tunit)
    {
        size_t pos = fcolumns.back()->getPosition()+1;
        size_t nrows = fcolumns.front()->size();

        switch(type)
        {
            case tsbyte:
                {
                    FITScolumn<int8_t>* col = new FITScolumn<int8_t>(cname, type, tunit,pos);
                    for(size_t n = 0; n < nrows; n++)
                        col->push_back(int8_t(0));

                    fcolumns.push_back(std::unique_ptr<FITSform>(col));
                    break;
                }

            case tbyte:
                {
                    FITScolumn<uint8_t>* col = new FITScolumn<uint8_t>(cname, type, tunit,pos);
                    for(size_t n = 0; n < nrows; n++)
                        col->push_back(uint8_t(0));

                    fcolumns.push_back(std::unique_ptr<FITSform>(col));
                    break;
                }

            case tshort:
                {
                    FITScolumn<int16_t>* col = new FITScolumn<int16_t>(cname, type, tunit,pos);
                    for(size_t n = 0; n < nrows; n++)
                        col->push_back(int16_t(0));

                    fcolumns.push_back(std::unique_ptr<FITSform>(col));
                    break;
                }
            
            case tushort:
                {
                    FITScolumn<uint16_t>* col = new FITScolumn<uint16_t>(cname, type, tunit,pos);
                    for(size_t n = 0; n < nrows; n++)
                        col->push_back(uint16_t(0));

                    fcolumns.push_back(std::unique_ptr<FITSform>(col));
                    break;
                }

            case tint:
            case tlong:
                {
                    FITScolumn<int32_t>* col = new FITScolumn<int32_t>(cname, type, tunit,pos);
                    for(size_t n = 0; n < nrows; n++)
                        col->push_back(int32_t(0));

                    fcolumns.push_back(std::unique_ptr<FITSform>(col));
                    break;
                }

            case tuint:
            case tulong:
                {
                    FITScolumn<uint32_t>* col = new FITScolumn<uint32_t>(cname, type, tunit,pos);
                    for(size_t n = 0; n < nrows; n++)
                        col->push_back(uint32_t(0));

                    fcolumns.push_back(std::unique_ptr<FITSform>(col));
                    break;
                }

            case tlonglong:
                {
                    FITScolumn<int64_t>* col = new FITScolumn<int64_t>(cname, type, tunit,pos);
                    for(size_t n = 0; n < nrows; n++)
                        col->push_back(int64_t(0));

                    fcolumns.push_back(std::unique_ptr<FITSform>(col));
                    break;
                }

            case tulonglong:
                {
                    FITScolumn<uint64_t>* col = new FITScolumn<uint64_t>(cname, type, tunit,pos);
                    for(size_t n = 0; n < nrows; n++)
                        col->push_back(uint64_t(0));

                    fcolumns.push_back(std::unique_ptr<FITSform>(col));
                    break;
                }

            case tfloat:
                {
                    FITScolumn<float>* col = new FITScolumn<float>(cname, type, tunit,pos);
                    for(size_t n = 0; n < nrows; n++)
                        col->push_back(float(0));

                    fcolumns.push_back(std::unique_ptr<FITSform>(col));
                    break;
                }

            case tdouble:
                {
                    FITScolumn<double>* col = new FITScolumn<double>(cname, type, tunit,pos);
                    for(size_t n = 0; n < nrows; n++)
                        col->push_back(double(0));

                    fcolumns.push_back(std::unique_ptr<FITSform>(col));
                    break;
                }

            case tstring:
                {
                    FITScolumn<std::string>* col = new FITScolumn<std::string>(cname, type, tunit,pos);
                    for(size_t n = 0; n < nrows; n++)
                        col->push_back(std::string("NULL"));

                    fcolumns.push_back(std::unique_ptr<FITSform>(col));
                    break;
                }

            case tbit:
                {
                    FITScolumn<bool>* col = new FITScolumn<bool>(cname, type, tunit, pos);
                    for(size_t n = 0; n < nrows; n++)
                        col->push_back(0u);

                    fcolumns.push_back(std::unique_ptr<FITSform>(col));
                    break;
                }

            case tlogical:
                {
                    FITScolumn<bool>* col = new FITScolumn<bool>(cname, type, tunit ,pos);
                    for(size_t n = 0; n < nrows; n++)
                        col->push_back(false);

                    fcolumns.push_back(std::unique_ptr<FITSform>(col));
                    break;
                }

            case tcplx:
                {
                    FITScolumn<FITSform::complex>* col = new FITScolumn<FITSform::complex>(cname, type, tunit,pos);
                    for(size_t n = 0; n < nrows; n++)
                        col->push_back(FITSform::complex(0.0f,0.0f));

                    fcolumns.push_back(std::unique_ptr<FITSform>(col));
                    break;
                }

            case tdbcplx:
                {
                    FITScolumn<FITSform::dblcomplex>* col = new FITScolumn<FITSform::dblcomplex>(cname, type, tunit,pos);
                    for(size_t n = 0; n < nrows; n++)
                        col->push_back(FITSform::dblcomplex(0.0,0.0));

                    fcolumns.push_back(std::unique_ptr<FITSform>(col));
                    break;
                }
                
            default:
                throw FITSexception(BAD_TFORM_DTYPE,"FITStable","InsertColumn","Unsupported data type for the new column.");
        }

        
        return;
    }
    
    /**
     @brief Append a new column into the FITS file
     @details Insert new column into the FITS file and fill the column rows with the corrsponding value.
     @note Note that if the column already exist, it will reaise an exception.
     
     @param col The column that will be inserted into the table.
     */
    void FITStable::InsertColumn( std::shared_ptr<FITSform> col )
    {
        bool isEmpty = false;
        
        isEmpty |= (fcolumns.size() == 0); 

        if(!isEmpty && fcolumns.front()->size() < 1)
            isEmpty = true;

        if(!isEmpty)
        {
            size_t nrows = fcolumns.front()->size();
            if(col->size() != nrows)
            {
                throw FITSexception(BAD_DIMEN,"FITStable","InsertColumn","The number of rows in the new column does not match the   number of rows in the table.");
            }
        }

        col->setPosition(fcolumns.size()+1);
        fcolumns.push_back(col->clone());

    }
    
#pragma endregion
#pragma region 2- Inseting value to an existing column
    
    /**
     @brief Write FITS columns to FITS file
     @details Write the content of the FITScolumn to the FITS ASCII or BINARY table referenced by \c this.
     @param tform The data to be written
     @param start The row index to which one whish to start writting data
     */
    void FITStable::write(const std::shared_ptr<fitsfile>& _fptr_, const int64_t& start)
    {
        
        int tbl_status = 0;

        const int tfields = static_cast<int>(ncols());
        // Persistent storage for strings
        std::vector<std::string> name_store;  name_store.reserve(tfields);
        std::vector<std::string> form_store;  form_store.reserve(tfields);
        std::vector<std::string> unit_store;  unit_store.reserve(tfields);

        for(const auto& c : fcolumns)
        {
            name_store.push_back(c->getName());        // TTYPEn
            form_store.push_back(c->getTTYPE());       // TFORMn
            unit_store.push_back(c->getUnit());        // TUNITn (may be empty)
        }

        // Arrays of C pointers referencing stable storage
        std::vector<char*> ttype_arr; ttype_arr.reserve(tfields);
        std::vector<char*> tform_arr; tform_arr.reserve(tfields);
        std::vector<char*> tunit_arr; tunit_arr.reserve(tfields);
        for(int i=0;i<tfields;++i)
        {
            ttype_arr.push_back(const_cast<char*>(name_store[static_cast<size_t>(i)].c_str()));
            tform_arr.push_back(const_cast<char*>(form_store[static_cast<size_t>(i)].c_str()));
            tunit_arr.push_back(unit_store[static_cast<size_t>(i)].empty()
                                ? nullptr
                                : const_cast<char*>(unit_store[static_cast<size_t>(i)].c_str()));
        }

        int hdu_num=0;

        std::shared_ptr <fitsfile> fptr;
        {
            CFITSIOGuard guard;
            fptr = _fptr_;
        }

        //1- Move to the corret HDU if it exist in the corresponding FITS file. Create new table otherwize
        if(hdu.Exists("EXTNAME") && hdu.GetValueForKey("EXTNAME") != "NO NAME")
        {
            char extname[81];
            std::strncpy(extname, hdu.GetValueForKey("EXTNAME").c_str(), 80);
            extname[80] = '\0';
            try
            {
                ffmnhd(fptr.get(), ANY_HDU, extname, 0, &tbl_status);

                if(tbl_status)
                    throw FITSexception(tbl_status,"FITStable","writeArray");

                fits_get_hdu_num(fptr.get(), &hdu_num);
            }
            catch(...)
            {
                tbl_status = 0; //Reset status
                fits_create_tbl(fptr.get(),
                                (ftbl_type == tbinary)?BINARY_TBL:ASCII_TBL,
                                (LONGLONG) 0,
                                tfields,
                                ttype_arr.data(),
                                tform_arr.data(),
                                tunit_arr.data(),
                                extname,
                                &tbl_status);
                
                if(tbl_status)
                    throw FITSexception(tbl_status,"FITStable","writeArray");
            }
        }
        else
        {
            fits_create_tbl(fptr.get(),
                            (ftbl_type == tbinary)?BINARY_TBL:ASCII_TBL,
                            (LONGLONG)  0,
                            tfields,
                            ttype_arr.data(),
                            tform_arr.data(),
                            tunit_arr.data(),
                            NULL,
                            &tbl_status);
                        
            if(tbl_status)
                throw FITSexception(tbl_status,"FITStable","writeArray");
        }

        int64_t first_row = (start <= 0) ? 1 : start;
        
        if(first_row < 1 || first_row > static_cast<int64_t>(nrows()+1))
        {
            tbl_status  = BAD_ROW_NUM;
            throw FITSexception(tbl_status,"FITStable","writeArray");
        }
        
        for(columns_list::const_iterator n = fcolumns.cbegin(); n != fcolumns.cend(); n++)
        {
            (*n)->write(fptr, first_row);
        }

        return;
    }

    /**
     @brief Write FITS columns to FITS file
     @details Write the content of the FITScolumn to the FITS ASCII or BINARY table referenced by \c this.
     @param tform The data to be written
     @param start The row index to which one whish to start writting data
     */
    void FITStable::write(const std::string& filename, const int64_t& start, bool replace)
    {
        int img_status = 0;
        std::string _filename = filename;

        if(replace)
            _filename.insert(0,"!");
        else if(_filename[0] == '!')
        {
            _filename.erase(0,1);
        }
        
        fitsfile * raw_fptr = nullptr;
        if( fits_create_file(&raw_fptr, (char*) _filename.c_str(), &img_status ) )
        {
            throw FITSexception(img_status,"FITScube","Write","FILE : "+_filename);
        }
        std::shared_ptr<fitsfile> fptr(raw_fptr, [](fitsfile* p){ int status=0; fits_close_file(p, &status); });

        write(fptr, start);
        
        return;
    }
    
#pragma endregion
#pragma region 3- Updating value from an existing column
    
    
#pragma endregion

#pragma region -- Diagnoze
    
    /**
     @brief Dumping this FITStable instance.
     @details Print out information related to this FITStable.
     @param out output stream one which to send the information.
     */
    void FITStable::Dump( std::ostream& out) const
    {
        
        out<<"\033[31m --- "<< (hdu.Exists("EXTNAME")? hdu.GetValueForKey("EXTNAME") : "NO NAME")<<" --- \033[0m"<<std::endl;
        
        switch (ftbl_type)
        {
            case tascii:
                out <<"\033[31m   |- HDU TYPE :\033[0mASCII"<<std::endl;
                break;
                
            case tbinary:
                out <<"\033[31m   |- HDU TYPE :\033[0mBINARY"<<std::endl;
                break;
                
            default:
                break;
        }
        
        out<<"\033[32m   |- N ROWS   :\033[0m"<<nrows()<<std::endl
           <<"\033[32m   |- N COLS   :\033[0m"<<ncols()<<std::endl;
        
        for(columns_list::const_iterator it = fcolumns.cbegin(); it != fcolumns.cend(); it++)
        {
            (*it)->Dump(out);
        }
        
        out<<"\033[34m   `- \033[34mDONE\033[0m"<<std::endl;
        
    }

    void FITStable::toCSV(std::ostream& out, const char delimiter) const
    {
        auto csvEscape = [delimiter](const std::string& s) -> std::string
        {
            const bool needQuote = (s.find(delimiter) != std::string::npos) ||
                                   (s.find('"')      != std::string::npos) ||
                                   (s.find('\n')     != std::string::npos) ||
                                   (s.find('\r')     != std::string::npos);
            if(!needQuote) return s;

            std::string out;
            out.reserve(s.size() + 2);
            out.push_back('"');
            for(const char c : s)
            {
                if(c == '"') out += "\"\"";
                else out.push_back(c);
            }
            out.push_back('"');
            return out;
        };

        auto joinVector = [](const auto& v, const auto& elementToString) -> std::string
        {
            std::ostringstream oss;
            oss << '{';
            for(size_t i = 0; i < v.size(); ++i)
            {
                if(i) oss << ';';
                oss << elementToString(v[i]);
            }
            oss << '}';
            return oss.str();
        };

        // Header (names + units)
        const FITStable::clist meta = this->listColumns();

        // One line: each name followed by " [unit]" when the column has one.
        for(size_t i = 0; i < meta.size(); ++i)
        {
            if(i) out << delimiter;
            const std::string& unit = meta[i][2];
            out << csvEscape(unit.empty() ? meta[i][0] : (meta[i][0] + " [" + unit + "]"));
        }
        out << std::endl;

        // Data
        for(auto it = this->begin(); it != this->end(); ++it)
        {
            const RowIterator& row = it;
            for(size_t c = 0; c < meta.size(); ++c)
            {
                if(c) out << delimiter;

                const std::string& colName = meta[c][0];
                const auto& colPtr = this->getColumn(colName);
                const FITSform& col = *colPtr;
                const std::type_index payload = col.payloadType();

                std::string cell;
                switch(col.getType())
                {
                    case tsbyte:
                        if(payload == std::type_index(typeid(FITSform::int8Vector)))
                            cell = joinVector(row.at<FITSform::int8Vector>(colName), [](int8_t v){ return std::to_string(static_cast<int>(v)); });
                        else
                            cell = std::to_string(static_cast<int>(row.at<int8_t>(colName)));
                        break;

                    case tbyte:
                        if(payload == std::type_index(typeid(FITSform::uint8Vector)))
                            cell = joinVector(row.at<FITSform::uint8Vector>(colName), [](uint8_t v){ return std::to_string(static_cast<unsigned int>(v)); });
                        else
                            cell = std::to_string(static_cast<unsigned int>(row.at<uint8_t>(colName)));
                        break;

                    case tshort:
                        if(payload == std::type_index(typeid(FITSform::int16Vector)))
                            cell = joinVector(row.at<FITSform::int16Vector>(colName), [](int16_t v){ return std::to_string(static_cast<int>(v)); });
                        else
                            cell = std::to_string(static_cast<int>(row.at<int16_t>(colName)));
                        break;

                    case tushort:
                        if(payload == std::type_index(typeid(FITSform::uint16Vector)))
                            cell = joinVector(row.at<FITSform::uint16Vector>(colName), [](uint16_t v){ return std::to_string(static_cast<unsigned int>(v)); });
                        else
                            cell = std::to_string(static_cast<unsigned int>(row.at<uint16_t>(colName)));
                        break;

                    case tint:
                    case tlong:
                        if(payload == std::type_index(typeid(FITSform::int32Vector)))
                            cell = joinVector(row.at<FITSform::int32Vector>(colName), [](int32_t v){ return std::to_string(static_cast<long long>(v)); });
                        else
                            cell = std::to_string(static_cast<long long>(row.at<int32_t>(colName)));
                        break;

                    case tuint:
                    case tulong:
                        if(payload == std::type_index(typeid(FITSform::uint32Vector)))
                            cell = joinVector(row.at<FITSform::uint32Vector>(colName), [](uint32_t v){ return std::to_string(static_cast<unsigned long long>(v)); });
                        else
                            cell = std::to_string(static_cast<unsigned long long>(row.at<uint32_t>(colName)));
                        break;

                    case tlonglong:
                        if(payload == std::type_index(typeid(FITSform::int64Vector)))
                            cell = joinVector(row.at<FITSform::int64Vector>(colName), [](int64_t v){ return std::to_string(static_cast<long long>(v)); });
                        else
                            cell = std::to_string(static_cast<long long>(row.at<int64_t>(colName)));
                        break;

                    case tulonglong:
                        if(payload == std::type_index(typeid(FITSform::uint64Vector)))
                            cell = joinVector(row.at<FITSform::uint64Vector>(colName), [](uint64_t v){ return std::to_string(static_cast<unsigned long long>(v)); });
                        else
                            cell = std::to_string(static_cast<unsigned long long>(row.at<uint64_t>(colName)));
                        break;

                    case tfloat:
                        if(payload == std::type_index(typeid(FITSform::floatVector)))
                        {
                            const auto& v = row.at<FITSform::floatVector>(colName);
                            cell = joinVector(v, [](float x){ std::ostringstream oss; oss.imbue(std::locale::classic()); oss << x; return oss.str(); });
                        }
                        else
                        {
                            std::ostringstream oss; oss.imbue(std::locale::classic()); oss << row.at<float>(colName); cell = oss.str();
                        }
                        break;

                    case tdouble:
                        if(payload == std::type_index(typeid(FITSform::doubleVector)))
                        {
                            const auto& v = row.at<FITSform::doubleVector>(colName);
                            cell = joinVector(v, [](double x){ std::ostringstream oss; oss.imbue(std::locale::classic()); oss << x; return oss.str(); });
                        }
                        else
                        {
                            std::ostringstream oss; oss.imbue(std::locale::classic()); oss << row.at<double>(colName); cell = oss.str();
                        }
                        break;

                    case tstring:
                        if(payload == std::type_index(typeid(FITSform::stringVector)))
                            cell = joinVector(row.at<FITSform::stringVector>(colName), [](const std::string& s){ return s; });
                        else
                            cell = row.at<std::string>(colName);
                        break;

                    case tbit:
                    case tlogical:
                        if(payload == std::type_index(typeid(FITSform::boolVector)))
                            cell = joinVector(row.at<FITSform::boolVector>(colName), [](bool b){ return std::string(b ? "T" : "F"); });
                        else
                            cell = row.at<bool>(colName) ? "T" : "F";
                        break;

                    case tcplx:
                        if(payload == std::type_index(typeid(FITSform::complexVector)))
                        {
                            const auto& v = row.at<FITSform::complexVector>(colName);
                            cell = joinVector(v, [](const FITSform::complex& z)
                            {
                                std::ostringstream oss;
                                oss.imbue(std::locale::classic());
                                oss << '(' << z.first << ',' << z.second << ')';
                                return oss.str();
                            });
                        }
                        else
                        {
                            const FITSform::complex z = row.at<FITSform::complex>(colName);
                            std::ostringstream oss;
                            oss.imbue(std::locale::classic());
                            oss << '(' << z.first << ',' << z.second << ')';
                            cell = oss.str();
                        }
                        break;

                    case tdbcplx:
                        if(payload == std::type_index(typeid(FITSform::dblcomplexVector)))
                        {
                            const auto& v = row.at<FITSform::dblcomplexVector>(colName);
                            cell = joinVector(v, [](const FITSform::dblcomplex& z)
                            {
                                std::ostringstream oss;
                                oss.imbue(std::locale::classic());
                                oss << '(' << z.first << ',' << z.second << ')';
                                return oss.str();
                            });
                        }
                        else
                        {
                            const FITSform::dblcomplex z = row.at<FITSform::dblcomplex>(colName);
                            std::ostringstream oss;
                            oss.imbue(std::locale::classic());
                            oss << '(' << z.first << ',' << z.second << ')';
                            cell = oss.str();
                        }
                        break;

                    default:
                        cell.clear();
                        break;
                }

                out << csvEscape(cell);
            }
            out << std::endl;
        }
    }

    FITStable FITStable::fromCSV(std::istream& in, const char delimiter)
    {
        // One field of a line: a scalar holds one value, a vector "{a;b;...}" its elements.
        struct Field
        {
            bool vector = false;
            std::vector<std::string> values;
        };

        // Fields of one line: "..." quotes a field (a delimiter inside it is kept), "" is a quote inside it.
        // With 'vectors', a field whose first non-blank character is '{' is a vector, as toCSV() writes it,
        // quoted or not: its last non-blank character is '}' and its elements are separated by ';'.
        auto split = [delimiter](const std::string& line, const size_t number, const bool vectors)
        {
            std::vector<std::string> texts(1);
            bool quoted = false;
            for(size_t i = 0; i < line.size(); ++i)
            {
                const char c = line[i];
                if(quoted)
                {
                    if(c != '"')                                       texts.back() += c;
                    else if(i + 1 < line.size() && line[i + 1] == '"') { texts.back() += '"'; ++i; }
                    else                                               quoted = false;
                }
                else if(c == '"')       quoted = true;
                else if(c == delimiter) texts.emplace_back();
                else if(c != '\r')      texts.back() += c;
            }

            std::vector<Field> fields(texts.size());
            for(size_t f = 0; f < texts.size(); ++f)
            {
                const std::string& text = texts[f];
                const size_t first = text.find_first_not_of(" \t");
                if(!vectors || first == std::string::npos || text[first] != '{')
                {
                    fields[f].values.push_back(text);
                    continue;
                }

                const size_t last = text.find_last_not_of(" \t");
                if(text[last] != '}')
                    throw std::invalid_argument("FITStable::fromCSV: line " + std::to_string(number) + " has a '{' without '}'.");

                fields[f].vector = true;
                if(last > first + 1)    // "{}" has no element
                    for(size_t begin = first + 1; ; )
                    {
                        const size_t end = std::min(text.find(';', begin), last);
                        fields[f].values.push_back(text.substr(begin, end - begin));
                        if(end == last) break;
                        begin = end + 1;
                    }
            }
            return fields;
        };

        // Number held by a whole field, blanks around it allowed. "nan", "-nan" or "NaN", as toCSV() writes
        // a NaN, is NaN whatever the standard library: libstdc++ streams do not read it.
        auto toNumber = [](const std::string& field, double& value)
        {
            const size_t first = field.find_first_not_of(" \t");
            if(first != std::string::npos)
            {
                std::string word = field.substr(first, field.find_last_not_of(" \t") - first + 1);
                if(word[0] == '+' || word[0] == '-') word.erase(0, 1);
                std::transform(word.begin(), word.end(), word.begin(), [](unsigned char c){ return static_cast<char>(std::tolower(c)); });
                if(word == "nan")
                {
                    value = std::numeric_limits<double>::quiet_NaN();
                    return true;
                }
            }

            std::istringstream iss(field);
            iss.imbue(std::locale::classic());
            if(!(iss >> value)) return false;
            iss >> std::ws;
            return iss.eof();
        };

        // NULL value: empty or blank.
        auto isNull = [](const std::string& value){ return value.find_first_not_of(" \t") == std::string::npos; };

        std::vector< std::pair<size_t, std::vector<Field>> > lines;   // line number, fields
        size_t number = 0;
        for(std::string line; std::getline(in, line); )
        {
            ++number;
            const size_t first = line.find_first_not_of(" \t\r");
            if(first == std::string::npos || line[first] == '#')
                continue;   // blank line or comment
            lines.emplace_back(number, split(line, number, !lines.empty()));   // names are never vectors
        }
        if(lines.empty())
            throw std::invalid_argument("FITStable::fromCSV: no line of column names.");

        // Names, each followed by " [unit]" when the column has one: the unit is a last "[...]" with a blank
        // and a name before it, so that "[Fe/H]" and "flux[2]" are names without unit.
        std::vector<std::string> names, units;
        for(const Field& f : lines.front().second)
        {
            const std::string& name = f.values.front();
            const size_t end  = name.find_last_not_of(" \t");
            const size_t open = (end != std::string::npos && name[end] == ']') ? name.rfind('[', end) : std::string::npos;
            const size_t stop = (open != std::string::npos && open > 0) ? name.find_last_not_of(" \t", open - 1) : std::string::npos;
            if(stop != std::string::npos && stop + 1 < open)
            {
                names.push_back(name.substr(0, stop + 1));
                units.push_back(name.substr(open + 1, end - open - 1));
            }
            else
            {
                names.push_back(name);
                units.emplace_back();
            }
        }
        const size_t firstRow = 1;   // rows follow the names

        for(size_t r = firstRow; r < lines.size(); ++r)
            if(lines[r].second.size() != names.size())
                throw std::invalid_argument("FITStable::fromCSV: line " + std::to_string(lines[r].first) + " has " +
                                            std::to_string(lines[r].second.size()) + " fields for " +
                                            std::to_string(names.size()) + " columns.");

        const double null = std::numeric_limits<double>::quiet_NaN();

        FITStable table;
        for(size_t c = 0; c < names.size(); ++c)
        {
            // Vector column when one of its fields is a vector, as wide as the longest: shorter vectors, and
            // scalar fields taken as one element, are completed with NULL. Numeric when every value not NULL
            // is a number, one at least.
            bool   vectorColumn = false;
            bool   anyNumber    = false;
            bool   anyText      = false;
            size_t nelem        = 1;
            for(size_t r = firstRow; r < lines.size(); ++r)
            {
                const Field& f = lines[r].second[c];
                vectorColumn = vectorColumn || f.vector;
                nelem        = std::max(nelem, f.values.size());
                for(const std::string& value : f.values)
                {
                    double v;
                    if(isNull(value))          continue;
                    if(toNumber(value, v))     anyNumber = true;
                    else                       anyText   = true;
                }
            }
            const bool numeric = anyNumber && !anyText;

            if(vectorColumn && numeric)
            {
                auto col = std::make_shared< FITScolumn<FITSform::doubleVector> >(names[c], tdouble, units[c], c + 1);
                for(size_t r = firstRow; r < lines.size(); ++r)
                {
                    const std::vector<std::string>& values = lines[r].second[c].values;
                    FITSform::doubleVector cell(nelem, null);
                    for(size_t k = 0; k < values.size(); ++k)
                        if(!isNull(values[k])) toNumber(values[k], cell[k]);
                    col->push_back(cell);
                }
                table.InsertColumn(col);
            }
            else if(vectorColumn)
            {
                auto col = std::make_shared< FITScolumn<FITSform::stringVector> >(names[c], tstring, units[c], c + 1);
                for(size_t r = firstRow; r < lines.size(); ++r)
                {
                    FITSform::stringVector cell = lines[r].second[c].values;
                    cell.resize(nelem);    // NULL: empty string
                    col->push_back(cell);
                }
                table.InsertColumn(col);
            }
            else if(numeric)
            {
                auto col = std::make_shared< FITScolumn<double> >(names[c], tdouble, units[c], c + 1);
                for(size_t r = firstRow; r < lines.size(); ++r)
                {
                    const std::string& value = lines[r].second[c].values.front();
                    double cell = null;
                    if(!isNull(value)) toNumber(value, cell);
                    col->push_back(cell);
                }
                table.InsertColumn(col);
            }
            else
            {
                auto col = std::make_shared< FITScolumn<std::string> >(names[c], tstring, units[c], c + 1);
                for(size_t r = firstRow; r < lines.size(); ++r)
                    col->push_back(lines[r].second[c].values.front());
                table.InsertColumn(col);
            }
        }
        return table;
    }

#pragma endregion
#pragma endregion

#pragma region - FITScolumn template specialization
    /**
     * @brief Explicit template instantiations for supported column types.
     */
    template class FITScolumn< bool >;
    template class FITScolumn< uint32_t>;
    template class FITScolumn< FITSform::complex>;
    template class FITScolumn< FITSform::dblcomplex>;
    template class FITScolumn< std::string >;
    template class FITScolumn< std::vector<std::string> >;
    template class FITScolumn< FITSform::boolVector >;

#pragma endregion

}

