// Asks FEBio for every feature it has registered, and writes them as catalogue.json. FEBio itself is not
// changed.
#include <FEBioLib/FEBioModel.h>
#include <FEBioLib/febio.h>
#include <FEBioLib/version.h>
#include <FECore/FECoreFactory.h>
#include <FECore/FECoreKernel.h>
#include <FECore/FEParamValidator.h>
#include <FECore/FEProperty.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <memory>
#include <new>
#include <string>
#include <vector>

// FEBio leaves some values unset, so they hold whatever an earlier object left in memory, and one feature
// even stops the program. Here all new memory is filled, also inside FEBio's libraries: with zeros, or with
// something else to find out which values nobody sets.
static int in_new_memory = 0;
void* operator new(std::size_t size) {
    if (void* memory = std::malloc(size > 0 ? size : 1)) return std::memset(memory, in_new_memory, size);
    throw std::bad_alloc();
}
void operator delete(void* memory) noexcept { std::free(memory); }
void operator delete(void* memory, std::size_t) noexcept { std::free(memory); }

namespace {

std::string quoted(const char* text) {
    std::string out = "\"";
    for (const char* c = text != nullptr ? text : ""; *c != 0; ++c) {
        if (*c == '"' || *c == '\\') out += '\\';
        if (static_cast<unsigned char>(*c) >= 32) out += *c;
    }
    return out + '"';
}
std::string quoted(const std::string& text) { return quoted(text.c_str()); }

/// FEMATERIAL_ID becomes material. FEBio's own word stays, so that its manual can be searched for it.
std::string kind_of(const FECoreFactory& feature) {
    static const std::map<std::string, std::string> clearer{
        {"BC", "boundary condition"},
        {"IC", "initial condition"},
        {"MATERIALPROP", "material property"},
        {"NLCONSTRAINT", "constraint"},
        {"SURFACEINTERACTION", "contact"},
        {"PLOTDATA", "plot data"},
        {"LOGNODEDATA", "log node data"},
        {"LOGFACEDATA", "log face data"},
        {"LOGELEMDATA", "log element data"},
        {"LOGOBJECTDATA", "log object data"},
        {"LOGDOMAINDATA", "log domain data"},
        {"LOGNLCONSTRAINTDATA", "log constraint data"},
        {"LOGSURFACEDATA", "log surface data"},
        {"LOGMODELDATA", "log model data"},
        {"DISCRETEMATERIAL", "discrete material"},
        {"GLOBALDATA", "global data"},
        {"SOLIDDOMAIN", "solid domain"},
        {"SHELLDOMAIN", "shell domain"},
        {"BEAMDOMAIN", "beam domain"},
        {"DISCRETEDOMAIN", "discrete domain"},
        {"MESHDATAGENERATOR", "mesh data generator"},
        {"LOADCONTROLLER", "load controller"},
        {"SCALARVALUATOR", "number"},
        {"VEC3DVALUATOR", "vector"},
        {"MAT3DVALUATOR", "matrix"},
        {"MAT3DSVALUATOR", "symmetric matrix"},
        {"FUNCTION1D", "function"},
        {"LINEARSOLVER", "linear solver"},
        {"MESHADAPTOR", "mesh adaptor"},
        {"MESHADAPTORCRITERION", "mesh adaptor criterion"},
        {"NEWTONSTRATEGY", "newton strategy"},
        {"TIMECONTROLLER", "time stepper"},
        {"EIGENSOLVER", "eigensolver"},
        {"DATARECORD", "data record"},
    };
    std::string word = FECoreKernel::SuperClassString(feature.GetSuperClassID());
    word = word.substr(2, word.rfind("_ID") - 2);
    if (const auto found = clearer.find(word); found != clearer.end()) return found->second;
    for (char& c : word) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return word;
}

const char* type_of(FEParamType type) {
    switch (type) {
        case FE_PARAM_INT:
            return "whole";
        case FE_PARAM_BOOL:
            return "flag";
        case FE_PARAM_DOUBLE:
            return "number";
        case FE_PARAM_DOUBLE_MAPPED:
            return "number, also from a map or formula";
        case FE_PARAM_VEC2D:
            return "2 numbers";
        case FE_PARAM_VEC3D:
            return "3 numbers";
        case FE_PARAM_VEC3D_MAPPED:
            return "3 numbers, also from a map or formula";
        case FE_PARAM_MAT3D:
            return "9 numbers";
        case FE_PARAM_MAT3D_MAPPED:
            return "9 numbers, also from a map or formula";
        case FE_PARAM_MAT3DS:
            return "6 numbers";
        case FE_PARAM_MAT3DS_MAPPED:
            return "6 numbers, also from a map or formula";
        case FE_PARAM_TENS3DRS:
            return "18 numbers";
        case FE_PARAM_STRING:
        case FE_PARAM_STD_STRING:
            return "text";
        case FE_PARAM_STD_VECTOR_INT:
            return "list of whole numbers";
        case FE_PARAM_DATA_ARRAY:
        case FE_PARAM_STD_VECTOR_DOUBLE:
            return "list of numbers";
        case FE_PARAM_STD_VECTOR_VEC2D:
            return "list of pairs";
        case FE_PARAM_STD_VECTOR_STRING:
            return "list of texts";
        default:
            return "other";
    }
}

/// FEBio writes units as letters for mass, length, and so on. All our files are in SI.
std::string unit_of(const char* letters) {
    static const std::map<char, std::string> si{{'M', "kg"},  {'L', "m"},       {'t', "s"}, {'T', "K"},
                                                {'P', "Pa"},  {'F', "N"},       {'E', "J"}, {'W', "W"},
                                                {'n', "mol"}, {'c', "mol/m^3"}, {'I', "A"}, {'V', "V"},
                                                {'d', "deg"}, {'r', "rad"},     {'R', "K"}, {'.', "*"}};
    std::string out;
    for (const char* c = letters != nullptr ? letters : ""; *c != 0; ++c) {
        const auto found = si.find(*c);
        out += found != si.end() ? found->second : std::string(1, *c);
    }
    return out;
}

std::string number(double value) {
    char text[32];
    std::snprintf(text, sizeof text, "%g", value);
    return text;
}

std::string limits_of(FEParam& setting) {
    RANGE range(FE_DONT_CARE);
    if (auto* one = dynamic_cast<FEIntValidator*>(setting.GetValidator())) range = one->GetRange();
    if (auto* one = dynamic_cast<FEDoubleValidator*>(setting.GetValidator())) range = one->GetRange();
    if (auto* one = dynamic_cast<FEParamDoubleValidator*>(setting.GetValidator())) range = one->GetRange();
    const std::string low = number(range.m_fmin), high = number(range.m_fmax);
    switch (range.m_rt) {
        case FE_GREATER:
            return "> " + low;
        case FE_GREATER_OR_EQUAL:
            return ">= " + low;
        case FE_LESS:
            return "< " + low;
        case FE_LESS_OR_EQUAL:
            return "<= " + low;
        case FE_OPEN:
            return "> " + low + " and < " + high;
        case FE_CLOSED:
            return ">= " + low + " and <= " + high;
        case FE_LEFT_OPEN:
            return "> " + low + " and <= " + high;
        case FE_RIGHT_OPEN:
            return ">= " + low + " and < " + high;
        case FE_NOT_EQUAL:
            return "not " + low;
        default:
            return "";
    }
}

/// null when FEBio leaves the value open.
std::string standard_of(FEParam& setting) {
    if (setting.dim() != 1) return "null";
    if (setting.type() == FE_PARAM_INT) return std::to_string(setting.value<int>());
    if (setting.type() == FE_PARAM_BOOL) return setting.value<bool>() ? "true" : "false";
    if (setting.type() == FE_PARAM_DOUBLE) {
        const std::string text = number(setting.value<double>());
        return text.find_first_of("ni") == std::string::npos ? text : "null";  // nan and inf are not JSON
    }
    return "null";
}

/// FEBio keeps the words one after another, each ended by a zero, with an empty one at the end. A word such
/// as
/// $(solutes) stands alone: the choices are the names that the model itself gives.
std::string choices_of(const FEParam& setting) {
    if (setting.enums() != nullptr && *setting.enums() == '$') return quoted(setting.enums());
    std::string out;
    for (const char* word = setting.enums(); word != nullptr && *word != 0; word += std::strlen(word) + 1) {
        out += (out.empty() ? "" : ",") + quoted(word);
    }
    return out;
}

std::vector<std::string> standards_of(FECoreBase& feature) {
    std::vector<std::string> all;
    auto next = feature.GetParameterList().first();
    for (int i = 0; i < feature.GetParameterList().Parameters(); ++i, ++next)
        all.push_back(standard_of(*next));
    return all;
}

FECoreBase* make(const FECoreFactory& feature, const std::string& module) {
    // Some features read their model while they are made, so each gets one of its own kind.
    auto model = std::make_unique<FEBioModel>();
    model->SetActiveModule(module == "core" ? "solid" : module);
    // Never deleted: many features expect the model to do that.
    return feature.CreateInstance(model.release());
}

/// The standard values, with null for those that change with what was in memory before. The second one is
/// made in a process of its own, because it may stop there.
std::vector<std::string> true_standards(FECoreBase& made, const FECoreFactory& feature,
                                        const std::string& module) {
    static char* changes =
        static_cast<char*>(mmap(nullptr, 4096, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0));
    auto standards = standards_of(made);
    std::memset(changes, 0, 4096);
    const pid_t child = fork();
    if (child == 0) {
        in_new_memory = 0x41;
        const auto others = standards_of(*make(feature, module));
        for (std::size_t i = 0; i < others.size(); ++i) changes[i] = others[i] != standards[i] ? 1 : 0;
        _exit(0);
    }
    waitpid(child, nullptr, 0);
    for (std::size_t i = 0; i < standards.size(); ++i) {
        if (changes[i] != 0) standards[i] = "null";
    }
    return standards;
}

std::string settings_of(FECoreBase& feature, const std::vector<std::string>& standards) {
    std::string out;
    FEParameterList& list = feature.GetParameterList();
    auto next = list.first();
    for (int i = 0; i < list.Parameters(); ++i, ++next) {
        FEParam& one = *next;
        out += out.empty() ? "" : ",";
        out += "{\"name\":" + quoted(one.name()) + ",\"type\":" + quoted(type_of(one.type()));
        if (const auto unit = unit_of(one.units()); !unit.empty()) out += ",\"unit\":" + quoted(unit);
        out += ",\"standard\":" + standards[static_cast<std::size_t>(i)];
        if (const auto limits = limits_of(one); !limits.empty()) out += ",\"limits\":" + quoted(limits);
        if (const auto choices = choices_of(one); !choices.empty()) out += ",\"choices\":[" + choices + "]";
        if (std::strcmp(one.longName(), one.name()) != 0) out += ",\"help\":" + quoted(one.longName());
        if ((one.GetFlags() & FE_PARAM_ATTRIBUTE) != 0) out += ",\"attribute\":true";  // of its XML element
        out += "}";
    }
    return out;
}

std::string parts_of(FECoreBase& feature) {
    std::string out;
    for (int i = 0; i < feature.PropertyClasses(); ++i) {
        const auto* one = feature.PropertyClass(i);
        out += out.empty() ? "" : ",";
        out += "{\"name\":" + quoted(one->GetName()) + ",\"holds\":" + quoted(one->GetClassName()) +
               ",\"required\":" + (one->IsRequired() ? "true" : "false") + "}";
    }
    return out;
}

}  // namespace

int main(int count, char** words) {
    if (count != 2) {
        std::fprintf(stderr, "Give the file to write\n");
        return 2;
    }
    febio::InitLibrary();
    auto& kernel = FECoreKernel::GetInstance();
    kernel.ShowDeprecationWarnings(false);

    std::ofstream file(words[1]);
    file << "{\"tool\":\"febio\",\"version\":" << quoted(febio::getVersionString()) << ",\"features\":[";
    int failed = 0;
    for (int i = 0; i < kernel.FactoryClasses(); ++i) {
        const auto* feature = kernel.GetFactoryClass(i);
        const int id = feature->GetModuleID();
        const std::string module = id != 0 ? kernel.GetModuleNameFromId(id) : "core";
        FECoreBase* made = make(*feature, module);
        failed += made == nullptr ? 1 : 0;
        file << (i == 0 ? "\n" : ",\n") << "{\"name\":" << quoted(feature->GetTypeStr())
             << ",\"kind\":" << quoted(kind_of(*feature)) << ",\"group\":" << quoted(module)
             << ",\"class\":" << quoted(feature->GetClassName())
             << ",\"base\":" << quoted(feature->GetBaseClassName()) << ",\"settings\":["
             << (made != nullptr ? settings_of(*made, true_standards(*made, *feature, module)) : "")
             << "],\"parts\":[" << (made != nullptr ? parts_of(*made) : "") << "]}";
    }
    file << "\n]}\n";
    file.close();
    if (!file || failed > 0) {
        std::fprintf(stderr, "%d features could not be read\n", failed);
        return 1;
    }
    std::printf("%d features\n", kernel.FactoryClasses());
    std::fflush(stdout);
    std::_Exit(0);  // without FEBio's clean-up, because the models were left as they are
}
