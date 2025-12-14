#pragma once

#include <iostream>
#include <memory>
#include <list>
#include <thread>

bool FloatsEqual(double lhs, double rhs, int16_t scale = std::numeric_limits<int16_t>::epsilon())
{
    return lhs == rhs;
}

bool FloatIsZero(double rhs)
{
    return FloatsEqual(rhs, 0.f);
}

bool FloatLess(double rhs, double lhs, int16_t scale = std::numeric_limits<int16_t>::epsilon())
{
    return rhs - lhs < 0.f;
}

bool FloatIsLessZero(double rhs)
{
    return !FloatIsZero(rhs) && FloatLess(rhs, 0.f);
}

enum class EResult : int32_t
{
    Unknown,
    Success,
    Warning,
    Fail
};

bool IsSuccess(const EResult result)
{
    return result == EResult::Success;
}

bool IsContinue(const EResult result)
{
    return IsSuccess(result) || result == EResult::Warning;
}

bool IsNotContinue(const EResult result)
{
    return !IsContinue(result);
}

class IExecutableItem
{
public:
    IExecutableItem() = default;
    virtual ~IExecutableItem() = default;

    virtual EResult Init() = 0;
    virtual EResult Execute() = 0;
    virtual EResult Finish() = 0;
};

EResult ExecuteItem(IExecutableItem& item)
{
    if (IsContinue(item.Init()))
    {
        if (IsContinue(item.Execute()))
        {
            return item.Finish();
        }
    }

    return EResult::Fail;
}

class CTask : public IExecutableItem
{
public:
    CTask() = default;
    virtual ~CTask() = default;
};

class CStep : public IExecutableItem
{
public:
    CStep() = default;
    virtual ~CStep() = default;

    void AddTask(CTask& task)
    {
        m_tasks.emplace_back(&task);
    }

    virtual EResult Init() { return m_tasks.empty() ? EResult::Fail : EResult::Success; }

    EResult Execute() override
    {
        for (auto* task : m_tasks)
        {
            if (!IsContinue(ExecuteItem(*task)))
            {
                return EResult::Fail;
            }
        }

        return EResult::Success;
    }

    virtual EResult Finish()
    {
        return EResult::Success;
    }

protected:
    std::list<CTask*> m_tasks;
};

class IAlgorithm : public IExecutableItem
{
public:
    IAlgorithm() = default;
    virtual ~IAlgorithm() = default;
};

class CAlgorithm : public IAlgorithm
{
public:
    CAlgorithm() = default;
    ~CAlgorithm() = default;

    void AddStep(CStep& step)
    {
        m_items.emplace_back(&step);
    }

    void AddExecutableItem(IExecutableItem& item)
    {
        m_items.emplace_back(&item);
    }

    virtual EResult Init()
    {
        return m_items.empty() ? EResult::Fail : EResult::Success;
    }

    EResult Execute() override
    {
        for (auto* item : m_items)
        {
            if (IsNotContinue(ExecuteItem(*item)))
                return EResult::Fail;
        }

        return EResult::Success;
    }

    virtual EResult Finish()
    {
        return EResult::Success;
    }

private:
    std::list<IExecutableItem*> m_items;
};

using TLimitKind = int32_t;

class CMoneyPosition
{
public:
    CMoneyPosition(const std::string& currCode, const std::string& tag, const std::string& firmId, TLimitKind kind, double position)
        : m_currCode(currCode), m_tag(tag), m_firmId(firmId), m_limitKind(kind), m_initialPosition(position), m_currentPosition(position)
    {}

    ~CMoneyPosition() = default;

    TLimitKind GetLimitKind() const
    {
        return m_limitKind;
    }

    double CurrentPosition() const
    {
        return m_currentPosition;
    }

    double InitialPosition() const
    {
        return m_initialPosition;
    }

    void Increase(double val)
    {
        m_currentPosition += val;
    }

    void Decrease(double val)
    {
        m_currentPosition -= val;
    }

    const std::string& GetCurrCode() const
    {
        return m_currCode;
    }

    const std::string& GetTag() const
    {
        return m_tag;
    }

    const std::string& GetFirmId() const
    {
        return m_firmId;
    }

private:
    std::string m_currCode;
    std::string m_tag;
    std::string m_firmId;
    TLimitKind m_limitKind{-1};
    double m_initialPosition{0};
    double m_currentPosition{0};
};

using TMoney = CMoneyPosition;
using TMoneys = std::list<TMoney>;

using TMoneyRef = std::shared_ptr<CMoneyPosition>;
using TMoneyRefs = std::list<TMoneyRef>;

class CDepoPosition
{
public:
    CDepoPosition(const std::string& secCode, const std::string& firmId, const std::string& account, TLimitKind kind, double position)
        : m_secCode(secCode), m_firmId(firmId), m_account(account), m_limitKind(kind), m_initialPosition(position), m_currentPosition(position)
    {}

    CDepoPosition(const CDepoPosition& other)
    {

    }

    ~CDepoPosition() = default;

    TLimitKind GetLimitKind() const
    {
        return m_limitKind;
    }

    double CurrentPosition() const
    {
        return m_currentPosition;
    }

    double InitialPosition() const
    {
        return m_initialPosition;
    }

    void Increase(double val)
    {
        m_currentPosition += val;
    }

    void Decrease(double val)
    {
        m_currentPosition -= val;
    }

    const std::string& GetSecCode() const
    {
        return m_secCode;
    }

    const std::string& GetFirmId() const
    {
        return m_firmId;
    }

    const std::string& GetAccount() const
    {
        return m_account;
    }

private:
    std::string m_secCode;
    std::string m_firmId;
    std::string m_account;
    TLimitKind m_limitKind{-1};
    double m_initialPosition{0};
    double m_currentPosition{0};
};

using TDepo = CDepoPosition;
using TDepos = std::list<TDepo>;

using TDepoRef = std::shared_ptr<CDepoPosition>;
using TDepoRefs = std::list<TDepoRef>;

class CClientPortfolio
{
public:
    CClientPortfolio() = default;

    CClientPortfolio(const CClientPortfolio& other)
    {

    }

    CClientPortfolio(CClientPortfolio&& other)
    {

    }

    ~CClientPortfolio() = default;

    void AddDepo(const TDepo& depo)
    {
        m_depos.push_back(std::make_shared<TDepo>(depo));
        if (FloatIsLessZero(depo.CurrentPosition()))
        {
            m_debtDepos.push_back(m_depos.back());
        }
        else
        {
            m_fundDepos.push_back(m_depos.back());
        }
    }

    template<typename... Args>
    void AddDepo(Args... args)
    {
        m_depos.push_back(std::make_shared<TDepo>(args...));
        auto back = m_depos.back();
        if (FloatIsLessZero(back->CurrentPosition()))
        {
            m_debtDepos.push_back(m_depos.back());
        }
        else
        {
            m_fundDepos.push_back(m_depos.back());
        }
    }

    void AddMoney(const TMoney& money)
    {
        m_moneys.push_back(std::make_shared<TMoney>(money));
        if (FloatIsLessZero(money.CurrentPosition()))
        {
            m_debtMoneys.push_back(m_moneys.back());
        }
        else
        {
            m_fundMoneys.push_back(m_moneys.back());
        }
    }

    template<typename... Args>
    void AddMoney(Args... args)
    {
        m_moneys.push_back(std::make_shared<TMoney>(args...));
        auto back = m_moneys.back();
        if (FloatIsLessZero(back->CurrentPosition()))
        {
            m_debtMoneys.push_back(back);
        }
        else
        {
            m_fundMoneys.push_back(back);
        }
    }

    TMoneyRefs& GetMoneys()
    {
        return m_moneys;
    }

    const TMoneyRefs& GetMoneys() const
    {
        return m_moneys;
    }

    TMoneyRefs& GetDebtMoneys()
    {
        return m_debtMoneys;
    }

    const TMoneyRefs& GetDebtMoneys() const
    {
        return m_debtMoneys;
    }

    TMoneyRefs& GetFundMoneys()
    {
        return m_fundMoneys;
    }

    const TMoneyRefs& GetFundMoneys() const
    {
        return m_fundMoneys;
    }

    TDepoRefs& GetDepos()
    {
        return m_depos;
    }

    const TDepoRefs& GetDepos() const
    {
        return m_depos;
    }

    TDepoRefs& GetDebtDepos()
    {
        return m_debtDepos;
    }

    const TDepoRefs& GetDebtDepos() const
    {
        return m_debtDepos;
    }

    TDepoRefs& GetFundDepos()
    {
        return m_fundDepos;
    }

    const TDepoRefs& GetFundDepos() const
    {
        return m_fundDepos;
    }

private:
    TMoneyRefs m_moneys;
    TDepoRefs m_depos;

    TDepoRefs m_debtDepos;
    TDepoRefs m_fundDepos;

    TMoneyRefs m_debtMoneys;
    TMoneyRefs m_fundMoneys;
};

class CClient
{
public:
    CClient() = default;

    CClient(const CClient& other)
    {

    }

    CClient(const std::string& ccode, const std::string& firm)
        : m_clientCode(ccode), m_firmId(firm)
    {

    }

    CClient(CClient&& other)
    {

    }

    ~CClient() = default;

    const std::string& GetClientCode() const
    {
        return m_clientCode;
    }

    const std::string& GetFirmId() const
    {
        return m_firmId;
    }

    CClientPortfolio& GetPortfolio()
    {
        return m_portfolio;
    }

    const CClientPortfolio& GetPortfolio() const
    {
        return m_portfolio;
    }

private:
    std::string m_clientCode;
    std::string m_firmId;

    CClientPortfolio m_portfolio;
};



class CContext
{
public:
    CContext() = default;
    ~CContext() = default;
};

class CSimpleTask : public CTask
{
public:
    CSimpleTask() = default;
    ~CSimpleTask() = default;

    virtual EResult Init() { std::cout << "CSimpleTask Init = " << std::this_thread::get_id() << "\n"; return EResult::Success; };
    virtual EResult Execute() { std::cout << "CSimpleTask Execute = " << std::this_thread::get_id() << "\n"; return EResult::Success; };
    virtual EResult Finish() { std::cout << "CSimpleTask Finish = " << std::this_thread::get_id() << "\n"; return EResult::Success; };
};

void FillClient(CClient& client)
{
    auto& portfolio = client.GetPortfolio();

    portfolio.AddDepo("MSNG", "NC389", "ACOUNT1", 0, 1000.f);
    portfolio.AddDepo("SBER", "NC389", "ACOUNT1", 0, 100.f);
    portfolio.AddDepo("LKHL", "NC389", "ACOUNT1", 0, 50.f);
    portfolio.AddDepo("YNDX", "NC389", "ACOUNT1", 0, 500.f);
    portfolio.AddDepo("NLMK", "NC389", "ACOUNT1", 0, 250.f);

    portfolio.AddMoney("RUB", "EQTV", "NC389", 0, 10000.f);
    portfolio.AddMoney("USD", "EQTV", "NC389", 0, 10000.f);
    portfolio.AddMoney("EUR", "EQTV", "NC389", 0, 10000.f);
    portfolio.AddMoney("CNY", "EQTV", "NC389", 0, 10000.f);
}

void PrintPortfolio(const CClientPortfolio& portfolio)
{
    const auto& moneys = portfolio.GetMoneys();
    for (auto money : moneys)
    {
        std::cout << "currcode: " << money->GetCurrCode();
        std::cout << " tag: " << money->GetTag();
        std::cout << " position: " << money->CurrentPosition();
        std::cout << std::endl;
    }

    const auto& depos = portfolio.GetDepos();
    for (auto depo : depos)
    {
        std::cout << "seccode: " << depo->GetSecCode();
        std::cout << " trdacc: " << depo->GetAccount();
        std::cout << " position: " << depo->CurrentPosition();
        std::cout << std::endl;
    }
}

void PrintClient(const CClient& client)
{
    std::cout << "ccode: " << client.GetClientCode() << " firm: " << client.GetFirmId() << std::endl;

    PrintPortfolio(client.GetPortfolio());
}

int main()
{
    CClient cl1{"CL1","NC389"}, cl2{"CL2", "NC389"}, cl3{"CL3", "NC389"}, cl4{"CL4", "NC389"};

    FillClient(cl1);
    FillClient(cl2);
    FillClient(cl3);
    FillClient(cl4);

    PrintClient(cl1);
    PrintClient(cl2);
    PrintClient(cl3);
    PrintClient(cl4);

    return 0;
}

int main1()
{
    CSimpleTask task1, task2, task3;
    std::thread th(ExecuteItem, task1);
    std::thread th1(ExecuteItem, task2);
    std::thread th2(ExecuteItem, task3);

    th.join();
    th1.join();
    th2.join();

    return 0;
}