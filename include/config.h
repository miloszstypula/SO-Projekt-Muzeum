#ifndef CONFIG_H
#define CONFIG_H

namespace Config {
    constexpr int DEFAULT_CAPACITY = 10;
    constexpr int DEFAULT_VISITOR_COUNT = 20;

    constexpr char DEFAULT_SIMULATION_DATE[] = "2027-01-04";
    constexpr char DEFAULT_SIMULATION_TIME[] = "09:00";

    constexpr int CASHIER_COUNT = 1;
    constexpr int CHECKPOINT_COUNT = 2;
    constexpr int CHECKPOINT_CAPACITY = 3;
    constexpr int MAX_QUEUE_OVERTAKES = 5;

    constexpr int MIN_VISITOR_AGE = 1;
    constexpr int MAX_VISITOR_AGE = 100;
    constexpr int MIN_UNACCOMPANIED_AGE = 10;

    constexpr int PRICE_EEA = 22;
    constexpr int PRICE_NON_EEA = 32;
    constexpr int FREE_AGE_LIMIT = 18;
    constexpr int FREE_EEA_AGE_LIMIT = 26;
    constexpr int ONLINE_RESERVATION_PERCENT = 1;

    constexpr int MAX_BAG_LENGTH_CM = 55;
    constexpr int MAX_BAG_WIDTH_CM = 35;
    constexpr int MAX_BAG_HEIGHT_CM = 20;
}

#endif
