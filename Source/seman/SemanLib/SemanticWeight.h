#pragma once

const long MaxRelationLeapsCount = 4;

// semantic weight: the less the better, the min is the best
enum SemantiWeightComponentEnum : long
{
    ConnectedComponentsCount = 0,
    // проективно дерево или нет
    ProjectnessViolation,
    // =========   оценки качества отношений  (эти оценки делятся на общее количество отношений)
    // количество отношений, нарущающих предпочтительное направление
    DirectDisagree,
    //  число отношений, прошедших проверку на SF
    SemFetDisagree,
    //  сколько отношений прощло согласование по LEX
    LexFetAgreeCount,
    //  общая длина отношений в словах
    RelationsLength,
    //	количество отношений, которые втыкаются в узлы, часть речи которых не соответсвует природе отношений
    SemRelPOSViolationsCount,
    //  число отношений, которые взяты либо не из РОССа, либо из добавочных статей
    OptionalValencyPenalty,
    //  число отношений, которые синтаксически выражаются творительным и которые получены не из статей,
    //  а из пассивной трансформации (такие отношения считаются немного хуже обычных)
    InstrAgentRelsCount,
    // =========   порядок в тексте
    // количество узлов, которые нарушают порядок, указанный в CSemNode::m_ValsLayout
    ValencyDisorder,
    // запрещено,  чтобы между двумя сыновьями одного узла, которые не является МНА-оператором,  стояла  одна запятая
    CommaBetweenBrothersExceptMNAViolationsCount,
    // количество отношений, между узлами которых находится только одна запятая, а этого быть не должно
    OnlyCommaBetweenViolationsCount,
    // =========   синтаксические критерии
    //  совпала ли вершина структуры с синтаксическим сказуемым
    AgreeWithSyntaxTop,
    //  может ли текущая вершина быть вершиной по синт. ее свойствам
    // (например, личные местоимения не могут)
    TopAgreeWithSyntaxCriteria,
    // проверка согласования подлежащего и сказуемого
    SubjectPredicateViolationsCount,
    // нарушения согласования с полем RESTR
    GramRestrViolationsCount,
    // ========   лексические критерии (для конкретных случаев)
    // число операторов однородности, которые имеют только одну стрелку (это плохо!)
    MNAViolationsCount,
    //  число копульных узлов, у которых число валентностей не равно двум
    CopulViolationsCount,
    //  количество словосочетаний
    CollocsCount,
    //  количество оборотоов с GF = ОБСТ_ГР
    OborotAdverbialCount,
    //  количество лексических функций
    LexFunctsCount,
    //  отсутствие обязательной
    ObligatoryValencyViolation,
    //  число узлов с DOMAIN = разг
    ColloquialInterps,
    //  число узлов, у которых одинаковые DOMAIN =/= общ
    CorporaGleiche,
    //  число узлов, у которых одинаковые DOMAIN =/= общ
    PassiveValencyPenalty,
    //  число операторов однородностей (MUA), у которых все члены имеют хотя бы одну	// общую  SF
    SemFetAgreeMNACount,
    //  Сумма WordWeight
    WordWeightCount,
    // некоторые семантические проверки, которые повышают вес
    MiscSemAgree,
    // если у причастия  нет актантов будем понижать ему вес,
    // чтобы выбралось прилагательное или существительное
    PrichastieWithoutActantsCount,
    //
    SAMNodeViolation,
    //
    PanicMode,
    // the syntax attached a word to the noun on its left (ГЕНИТ_ИГ), but the tree makes it the direct object (п_доп)
    // of a word on its right: "Распад СССР привел к ..." is not "привел СССР"
    GenitGroupBrokenByObject,
    // a free adjunct (an optional valency of an addition article, "? LOK" of +СУЩ) is taken by a noun, not by the
    // predicate of the clause: "В 1926 году в Ереване начались ..." is not "году в Ереване"
    AdjunctNotAtPredicate,
    // the conjunction "чем" (COMP) attaches a clause to a word of a clause without a comparative, while a neighbouring
    // clause can have one: "понятно, что руководство с куда большим (БОЛЬШИЙ) успехом развалит страну, чем все армии"
    ChemWithoutComparative,
    // a free adjunct (an adverb, an optional prepositional group) of the chain "a finite verb (a predicative) + its
    // infinitive" attached against the word order: before both words it belongs to the finite verb ("в стране
    // пытаются создать": SynTagRus train 79% obl, 97% advmod), after both to the infinitive (95%, 92%)
    AdjunctFiniteInfinitiveOrder,
    // minus the sum of the lexical association (PMI x 10, clipped to [-3, 3]) of the relations by the head-dependent
    // pairs harvested from Flibusta (Dicts/SemanPMI; dev2 F1 0.782 -> 0.785 with 0.3)
    LexAssocPMI,
    //
    SemantiWeightComponentSize
};

enum struct WeightType
{
    Weight1,
    Weight2,
    Weight3
};

struct TreeVariantDefaultValue
{
    SemantiWeightComponentEnum Type;
    std::string Name;
    double DefaultValue;
    WeightType _WeightType;
};

class TreeVariantValueCoefs
{
    SemantiWeightComponentEnum GetSemantiWeightComponentByString(const std::string& s) const;
    void InitAllComponents();

public:
    std::vector<TreeVariantDefaultValue> AllComponents;
    std::vector<double> Coefs;

    TreeVariantValueCoefs();
    void ReadOneCoef(std::string s);
    std::string GetCoefsString() const;
};

class TreeVariantValue
{
    const TreeVariantValueCoefs* Coefs;
    std::vector<long> Weights;
    long GetWeightByType(WeightType weightType, bool checkConnect, bool checkWordWeight) const;

public:
    TreeVariantValue& operator=(const TreeVariantValue& X);
    TreeVariantValue(const TreeVariantValueCoefs* coefs);
    TreeVariantValue();
    void SetCoefs(const TreeVariantValueCoefs* coefs);

    // все, кроме оценок качества отношений и ObligatoryValencyViolationCount
    long GetWeight1(bool checkConnect = true, bool checkWordWeight = true) const;

    // оценки качества отношений + ObligatoryValencyViolationCount
    long GetWeight2() const;
    // синтаксические оценки
    long GetWeight3() const;
    // Общая функция оценок
    long GetTreeWeight(bool checkConnect = true, bool checkWordWeight = true) const;
    bool operator==(const TreeVariantValue& X) const;
    bool operator<(const TreeVariantValue& X) const;
    std::string GetStr() const;
    std::string GetStrOfNotNull() const;
    std::string GetDifference(const TreeVariantValue& X) const;
    void SetWeight(SemantiWeightComponentEnum w, long value);
    long GetSingleWeight(SemantiWeightComponentEnum w) const;
    long GetWeightCoef(SemantiWeightComponentEnum w) const;
    bool IsPanic() const;
    void SetPanic();
};

const uint16_t Unhosted = 0xffff;
const uint16_t MustBeIgnored = 0xffff - 1;

class CTreeVariant
{
    // the size of m_TreeRels can really be more than 256 on some sentences
    std::vector<uint16_t> m_TreeRels;

public:
    void AddRel(uint16_t RelNo);
    void SetRel(uint16_t RelNo, uint16_t Value);
    void DeleteLast();
    uint16_t GetRel(uint16_t RelNo) const;
    size_t GetRelsCount() const;
};

/*
 в этом классе содержится адрес  и оценка 
 некоторого дерева одного лексического варианта
*/
struct CTreeOfLexVariantWeight
{
    // множество словосочетаний
    size_t m_SetCollocHypNo;
    // номер интерпретации в словосочетаниях
    size_t m_LexVariantNo;
    // оценка лучшего дерева в этом варианте
    TreeVariantValue m_BestValue;

    // вспомог. слоты
    long TreeVariantCount;
    long AllRelationsCount;

    long GetBestTreeWeight(bool checkConnect = true, bool checkWordWeight = true) const;
    long GetBestTreeWeight1(bool checkConnect = true, bool checkWordWeight = true) const;
    bool operator==(const CTreeOfLexVariantWeight& X) const;
    bool operator<(const CTreeOfLexVariantWeight& X) const;
};

struct CSyntaxClauseVariant
{
    // =====  определяющая информация
    // синтаксический номер клаузы
    long m_SyntaxClauseNo;
    // морфологический вариант клаузы
    long m_ClauseVariantNo;

    CSyntaxClauseVariant(long SyntaxClauseNo, long ClauseVariantNo)
    {
        m_SyntaxClauseNo = SyntaxClauseNo;
        m_ClauseVariantNo = ClauseVariantNo;
    };
    bool operator==(const CSyntaxClauseVariant& X) const
    {
        return (X.m_SyntaxClauseNo == m_SyntaxClauseNo) && (X.m_ClauseVariantNo == m_ClauseVariantNo);
    };
};

typedef std::vector<CTreeOfLexVariantWeight> CLexVariantWeightVector;
typedef std::pair<CTreeVariant, TreeVariantValue> TreeAndValue;
typedef std::vector<TreeAndValue> TreeAndValueVector;
