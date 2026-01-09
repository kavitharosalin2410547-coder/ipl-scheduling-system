#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>

#define MAX_TEAMS 10
#define MAX_VENUES 15
#define MAX_NAME_LENGTH 50
#define MAX_FIXTURES 200  // For a 10-team format, we'd have 90 league matches (n*(n-1))
#define MAX_RESTRICTION_DATES 30
#define MAX_DATE_LENGTH 12  // Format: DD-MM-YYYY

// Structure for date
typedef struct {
    int day;
    int month;
    int year;
} Date;

// Structure for venue
typedef struct {
    char name[MAX_NAME_LENGTH];
    int restrictionCount;
    Date restrictionDates[MAX_RESTRICTION_DATES];
} Venue;

// Structure for team
typedef struct {
    char name[MAX_NAME_LENGTH];
    char homeVenue[MAX_NAME_LENGTH];
    int matchesPlayed;
    int wins;
    int losses;
    int points;
    float netRunRate;
    int homeMatchesCount;
    int awayMatchesCount;
    int afternoonMatches;
    int eveningMatches;
    int consecutiveAwayGames;
    Date lastMatchDate;
    char lastMatchVenue[MAX_NAME_LENGTH];
} Team;

// Structure for a match
typedef struct {
    int matchId;
    Team* homeTeam;
    Team* awayTeam;
    char venue[MAX_NAME_LENGTH];
    Date matchDate;
    char time[10];  // 15:30 or 19:30
    bool isPlayed;
    bool isPlayoff;
    int playoffType;  // 1: Qualifier1, 2: Eliminator, 3: Qualifier2, 4: Final
    int homeTeamScore;
    int homeTeamWickets;
    float homeTeamOvers;
    int awayTeamScore;
    int awayTeamWickets;
    float awayTeamOvers;
} Match;

// Global variables
Team teams[MAX_TEAMS];
Venue venues[MAX_VENUES];
Match fixtures[MAX_FIXTURES];
int numTeams = 0;
int numVenues = 0;
int numFixtures = 0;
Date tournamentStartDate;
Date tournamentEndDate;

// Function declarations
void loadTeamsAndVenues();
void generateLeagueSchedule();
void displaySchedule();
void simulateMatches();
void calculatePointsTable();
void displayPointsTable();
void schedulePlayoffs();
void displayTeamFixtures(int teamIndex);
void saveScheduleToFile();
Date addDays(Date date, int days);
int compareDates(Date date1, Date date2);
bool isDateRestricted(char venueName[], Date date);
bool isWeekend(Date date);
bool canScheduleMatch(Team *homeTeam, Team *awayTeam, Date date);
int calculateTravelDay(char fromVenue[], char toVenue[]);
void sortTeamsByPoints();
int dateToDayNumber(Date date);
char* getPlayoffTypeName(int type);

// Main function
int main() {
    srand(time(NULL));  // Initialize random seed
   
    printf("===== IPL SCHEDULING SYSTEM =====\n\n");
   
    // Load teams and venues
    loadTeamsAndVenues();
   
    // Generate league schedule
    generateLeagueSchedule();
   
    // Display the schedule
    displaySchedule();
   
    // Simulate matches to populate points table
    simulateMatches();
   
    // Calculate and display points table
    calculatePointsTable();
    displayPointsTable();
   
    // Schedule and display playoffs
    schedulePlayoffs();
   
    // Save schedule to file
    saveScheduleToFile();
   
    return 0;
}

// Function to load teams and venues from user input
void loadTeamsAndVenues() {
    int i, j;
    char buffer[100];
   
    // Input tournament dates
    printf("Enter tournament start date (DD-MM-YYYY): ");
    scanf("%s", buffer);
    sscanf(buffer, "%d-%d-%d", &tournamentStartDate.day, &tournamentStartDate.month, &tournamentStartDate.year);
   
    printf("Enter tournament end date (DD-MM-YYYY): ");
    scanf("%s", buffer);
    sscanf(buffer, "%d-%d-%d", &tournamentEndDate.day, &tournamentEndDate.month, &tournamentEndDate.year);
   
    // Input number of teams
    printf("Enter number of teams (2-%d): ", MAX_TEAMS);
    scanf("%d", &numTeams);
   
    if (numTeams < 2 || numTeams > MAX_TEAMS) {
        printf("Invalid number of teams. Setting to default: 10\n");
        numTeams = 10;
    }
   
    // Input team details
    printf("\n--- Enter Team Details ---\n");
    for (i = 0; i < numTeams; i++) {
        printf("Enter name for Team %d: ", i+1);
        scanf("%s", teams[i].name);
       
        printf("Enter home venue for %s: ", teams[i].name);
        scanf("%s", teams[i].homeVenue);
       
        // Initialize team stats
        teams[i].matchesPlayed = 0;
        teams[i].wins = 0;
        teams[i].losses = 0;
        teams[i].points = 0;
        teams[i].netRunRate = 0.0;
        teams[i].homeMatchesCount = 0;
        teams[i].awayMatchesCount = 0;
        teams[i].afternoonMatches = 0;
        teams[i].eveningMatches = 0;
        teams[i].consecutiveAwayGames = 0;
        teams[i].lastMatchDate.day = 0;
        teams[i].lastMatchDate.month = 0;
        teams[i].lastMatchDate.year = 0;
    }
   
    // Collect all unique venues
    numVenues = 0;
    for (i = 0; i < numTeams; i++) {
        bool venueExists = false;
        for (j = 0; j < numVenues; j++) {
            if (strcmp(teams[i].homeVenue, venues[j].name) == 0) {
                venueExists = true;
                break;
            }
        }
       
        if (!venueExists) {
            strcpy(venues[numVenues].name, teams[i].homeVenue);
            venues[numVenues].restrictionCount = 0;
            numVenues++;
        }
    }
   
    // Input venue restrictions
    printf("\n--- Enter Venue Restrictions ---\n");
    for (i = 0; i < numVenues; i++) {
        printf("Enter number of restriction dates for %s: ", venues[i].name);
        scanf("%d", &venues[i].restrictionCount);
       
        for (j = 0; j < venues[i].restrictionCount; j++) {
            printf("Enter restriction date %d (DD-MM-YYYY): ", j+1);
            scanf("%s", buffer);
            sscanf(buffer, "%d-%d-%d", &venues[i].restrictionDates[j].day,
                   &venues[i].restrictionDates[j].month,
                   &venues[i].restrictionDates[j].year);
        }
    }
   
    printf("\nTeams and venues loaded successfully!\n");
}

// Function to generate the league schedule
void generateLeagueSchedule() {
    int i, j, k;
    Date currentDate = tournamentStartDate;
    numFixtures = 0;
   
    printf("\nGenerating league schedule...\n");
   
    // Each team plays with every other team twice (home and away)
    for (i = 0; i < numTeams; i++) {
        for (j = 0; j < numTeams; j++) {
            if (i != j) {
                // Home match for team i
                fixtures[numFixtures].matchId = numFixtures + 1;
                fixtures[numFixtures].homeTeam = &teams[i];
                fixtures[numFixtures].awayTeam = &teams[j];
                strcpy(fixtures[numFixtures].venue, teams[i].homeVenue);
                fixtures[numFixtures].isPlayed = false;
                fixtures[numFixtures].isPlayoff = false;
               
                // Find a suitable date and time for this match
                bool dateFound = false;
                while (!dateFound && compareDates(currentDate, tournamentEndDate) <= 0) {
                    if (!isDateRestricted(fixtures[numFixtures].venue, currentDate) &&
                        canScheduleMatch(&teams[i], &teams[j], currentDate)) {
                       
                        fixtures[numFixtures].matchDate = currentDate;
                       
                        // Assign time slot - if weekend, we can have double-headers
                        if (isWeekend(currentDate) && numFixtures > 0 &&
                            compareDates(fixtures[numFixtures-1].matchDate, currentDate) == 0) {
                            // This is a second match on a weekend
                            strcpy(fixtures[numFixtures].time, "19:30");
                            teams[i].eveningMatches++;
                            teams[j].eveningMatches++;
                        } else if (isWeekend(currentDate) && numFixtures < numTeams*(numTeams-1) - 1) {
                            // First match on a weekend, expect another to follow
                            strcpy(fixtures[numFixtures].time, "15:30");
                            teams[i].afternoonMatches++;
                            teams[j].afternoonMatches++;
                        } else {
                            // Weekday or last match, evening slot
                            strcpy(fixtures[numFixtures].time, "19:30");
                            teams[i].eveningMatches++;
                            teams[j].eveningMatches++;
                        }
                       
                        dateFound = true;
                        teams[i].homeMatchesCount++;
                        teams[j].awayMatchesCount++;
                       
                        // Update last match information
                        teams[i].lastMatchDate = currentDate;
                        teams[j].lastMatchDate = currentDate;
                        strcpy(teams[i].lastMatchVenue, fixtures[numFixtures].venue);
                        strcpy(teams[j].lastMatchVenue, fixtures[numFixtures].venue);
                       
                        // If it's a weekend and first match, don't advance the date yet
                        if (!(isWeekend(currentDate) && strcmp(fixtures[numFixtures].time, "15:30") == 0)) {
                            currentDate = addDays(currentDate, 1);
                        }
                    } else {
                        currentDate = addDays(currentDate, 1);
                    }
                }
                numFixtures++;
            }
        }
    }
   
    printf("League schedule generated with %d fixtures.\n", numFixtures);
}

// Function to display the full schedule
void displaySchedule() {
    int i;
   
    printf("\n===== IPL MATCH SCHEDULE =====\n");
    printf("%-5s %-12s %-20s %-20s %-20s %-10s %-10s\n",
           "ID", "Date", "Home Team", "Away Team", "Venue", "Time", "Type");
    printf("--------------------------------------------------------------------------------------------\n");
   
    for (i = 0; i < numFixtures; i++) {
        char dateStr[MAX_DATE_LENGTH];
        sprintf(dateStr, "%02d-%02d-%04d", fixtures[i].matchDate.day,
                fixtures[i].matchDate.month, fixtures[i].matchDate.year);
       
        printf("%-5d %-12s %-20s %-20s %-20s %-10s ",
               fixtures[i].matchId, dateStr,
               fixtures[i].homeTeam->name, fixtures[i].awayTeam->name,
               fixtures[i].venue, fixtures[i].time);
       
        if (fixtures[i].isPlayoff) {
            printf("%-10s\n", getPlayoffTypeName(fixtures[i].playoffType));
        } else {
            printf("League\n");
        }
    }
}

// Function to simulate match results
void simulateMatches() {
    int i;
   
    printf("\nSimulating match results...\n");
   
    for (i = 0; i < numFixtures; i++) {
        if (!fixtures[i].isPlayoff) {
            fixtures[i].isPlayed = true;
           
            // Generate random scores
            fixtures[i].homeTeamScore = 120 + (rand() % 101); // 120-220
            fixtures[i].homeTeamWickets = rand() % 11;  // 0-10 wickets
            fixtures[i].homeTeamOvers = 20.0;  // Full 20 overs
           
            fixtures[i].awayTeamScore = 120 + (rand() % 101);
            fixtures[i].awayTeamWickets = rand() % 11;
            fixtures[i].awayTeamOvers = 20.0;
           
            // Determine winner and update team stats
            Team *homeTeam = fixtures[i].homeTeam;
            Team *awayTeam = fixtures[i].awayTeam;
           
            homeTeam->matchesPlayed++;
            awayTeam->matchesPlayed++;
           
            if (fixtures[i].homeTeamScore > fixtures[i].awayTeamScore) {
                homeTeam->wins++;
                awayTeam->losses++;
                homeTeam->points += 2;
            } else if (fixtures[i].awayTeamScore > fixtures[i].homeTeamScore) {
                awayTeam->wins++;
                homeTeam->losses++;
                awayTeam->points += 2;
            } else {
                // In case of a tie, both teams get 1 point
                homeTeam->points += 1;
                awayTeam->points += 1;
            }
           
            // Update Net Run Rate (simplified version)
            float homeTeamRR = fixtures[i].homeTeamScore / 20.0;
            float awayTeamRR = fixtures[i].awayTeamScore / 20.0;
           
            homeTeam->netRunRate += (homeTeamRR - awayTeamRR) / numTeams;
            awayTeam->netRunRate += (awayTeamRR - homeTeamRR) / numTeams;
        }
    }
   
    printf("Match simulation completed!\n");
}

// Function to calculate points table
void calculatePointsTable() {
    // Points are already calculated during simulation
    // Just need to sort teams by points and NRR
    sortTeamsByPoints();
}

// Function to display points table
void displayPointsTable() {
    int i;
   
    printf("\n===== IPL POINTS TABLE =====\n");
    printf("%-5s %-20s %-5s %-5s %-5s %-7s %-10s\n",
           "Rank", "Team", "MP", "W", "L", "Pts", "NRR");
    printf("----------------------------------------------------\n");
   
    for (i = 0; i < numTeams; i++) {
        printf("%-5d %-20s %-5d %-5d %-5d %-7d %+.3f\n",
               i+1, teams[i].name, teams[i].matchesPlayed,
               teams[i].wins, teams[i].losses, teams[i].points,
               teams[i].netRunRate);
    }
}

// Function to schedule playoffs
void schedulePlayoffs() {
    Date currentDate;
    int daysAfterLeague = 2; // 2-day gap after league stage
   
    // Find the date of the last league match
    currentDate = fixtures[numFixtures-1].matchDate;
    currentDate = addDays(currentDate, daysAfterLeague);
   
    printf("\nScheduling playoffs...\n");
   
    // Qualifier 1: 1st vs 2nd
    fixtures[numFixtures].matchId = numFixtures + 1;
    fixtures[numFixtures].homeTeam = &teams[0]; // 1st ranked team
    fixtures[numFixtures].awayTeam = &teams[1]; // 2nd ranked team
    strcpy(fixtures[numFixtures].venue, venues[rand() % numVenues].name); // Random venue
    fixtures[numFixtures].matchDate = currentDate;
    strcpy(fixtures[numFixtures].time, "19:30");
    fixtures[numFixtures].isPlayed = false;
    fixtures[numFixtures].isPlayoff = true;
    fixtures[numFixtures].playoffType = 1; // Qualifier 1
   
    numFixtures++;
    currentDate = addDays(currentDate, 1);
   
    // Eliminator: 3rd vs 4th
    fixtures[numFixtures].matchId = numFixtures + 1;
    fixtures[numFixtures].homeTeam = &teams[2]; // 3rd ranked team
    fixtures[numFixtures].awayTeam = &teams[3]; // 4th ranked team
    strcpy(fixtures[numFixtures].venue, venues[rand() % numVenues].name);
    fixtures[numFixtures].matchDate = currentDate;
    strcpy(fixtures[numFixtures].time, "19:30");
    fixtures[numFixtures].isPlayed = false;
    fixtures[numFixtures].isPlayoff = true;
    fixtures[numFixtures].playoffType = 2; // Eliminator
   
    numFixtures++;
    currentDate = addDays(currentDate, 2);
   
    // Qualifier 2: Loser of Qualifier 1 vs Winner of Eliminator
    fixtures[numFixtures].matchId = numFixtures + 1;
    fixtures[numFixtures].homeTeam = &teams[1]; // Placeholder for loser of Q1
    fixtures[numFixtures].awayTeam = &teams[2]; // Placeholder for winner of Eliminator
    strcpy(fixtures[numFixtures].venue, venues[rand() % numVenues].name);
    fixtures[numFixtures].matchDate = currentDate;
    strcpy(fixtures[numFixtures].time, "19:30");
    fixtures[numFixtures].isPlayed = false;
    fixtures[numFixtures].isPlayoff = true;
    fixtures[numFixtures].playoffType = 3; // Qualifier 2
   
    numFixtures++;
    currentDate = addDays(currentDate, 2);
   
    // Final: Winner of Qualifier 1 vs Winner of Qualifier 2
    fixtures[numFixtures].matchId = numFixtures + 1;
    fixtures[numFixtures].homeTeam = &teams[0]; // Placeholder for winner of Q1
    fixtures[numFixtures].awayTeam = &teams[1]; // Placeholder for winner of Q2
    strcpy(fixtures[numFixtures].venue, venues[rand() % numVenues].name);
    fixtures[numFixtures].matchDate = currentDate;
    strcpy(fixtures[numFixtures].time, "19:30");
    fixtures[numFixtures].isPlayed = false;
    fixtures[numFixtures].isPlayoff = true;
    fixtures[numFixtures].playoffType = 4; // Final
   
    numFixtures++;
   
    printf("Playoffs scheduled successfully!\n");
}

// Function to display fixtures for a specific team
void displayTeamFixtures(int teamIndex) {
    int i;
    Team* team = &teams[teamIndex];
   
    printf("\n===== FIXTURES FOR %s =====\n", team->name);
    printf("%-5s %-12s %-20s %-20s %-20s %-10s %-10s\n",
           "ID", "Date", "Home Team", "Away Team", "Venue", "Time", "Type");
    printf("--------------------------------------------------------------------------------------------\n");
   
    for (i = 0; i < numFixtures; i++) {
        if (fixtures[i].homeTeam == team || fixtures[i].awayTeam == team) {
            char dateStr[MAX_DATE_LENGTH];
            sprintf(dateStr, "%02d-%02d-%04d", fixtures[i].matchDate.day,
                    fixtures[i].matchDate.month, fixtures[i].matchDate.year);
           
            printf("%-5d %-12s %-20s %-20s %-20s %-10s ",
                   fixtures[i].matchId, dateStr,
                   fixtures[i].homeTeam->name, fixtures[i].awayTeam->name,
                   fixtures[i].venue, fixtures[i].time);
           
            if (fixtures[i].isPlayoff) {
                printf("%-10s\n", getPlayoffTypeName(fixtures[i].playoffType));
            } else {
                printf("League\n");
            }
        }
    }
}

// Function to save schedule to file
void saveScheduleToFile() {
    FILE *fp;
    int i;
   
    fp = fopen("ipl_schedule.txt", "w");
    if (fp == NULL) {
        printf("Error opening file for writing.\n");
        return;
    }
   
    fprintf(fp, "===== IPL MATCH SCHEDULE =====\n");
    fprintf(fp, "%-5s %-12s %-20s %-20s %-20s %-10s %-10s\n",
           "ID", "Date", "Home Team", "Away Team", "Venue", "Time", "Type");
    fprintf(fp, "--------------------------------------------------------------------------------------------\n");
   
    for (i = 0; i < numFixtures; i++) {
        char dateStr[MAX_DATE_LENGTH];
        sprintf(dateStr, "%02d-%02d-%04d", fixtures[i].matchDate.day,
                fixtures[i].matchDate.month, fixtures[i].matchDate.year);
       
        fprintf(fp, "%-5d %-12s %-20s %-20s %-20s %-10s ",
               fixtures[i].matchId, dateStr,
               fixtures[i].homeTeam->name, fixtures[i].awayTeam->name,
               fixtures[i].venue, fixtures[i].time);
       
        if (fixtures[i].isPlayoff) {
            fprintf(fp, "%-10s\n", getPlayoffTypeName(fixtures[i].playoffType));
        } else {
            fprintf(fp, "League\n");
        }
    }
   
    // Also save points table
    fprintf(fp, "\n\n===== IPL POINTS TABLE =====\n");
    fprintf(fp, "%-5s %-20s %-5s %-5s %-5s %-7s %-10s\n",
           "Rank", "Team", "MP", "W", "L", "Pts", "NRR");
    fprintf(fp, "----------------------------------------------------\n");
   
    for (i = 0; i < numTeams; i++) {
        fprintf(fp, "%-5d %-20s %-5d %-5d %-5d %-7d %+.3f\n",
               i+1, teams[i].name, teams[i].matchesPlayed,
               teams[i].wins, teams[i].losses, teams[i].points,
               teams[i].netRunRate);
    }
   
    fclose(fp);
    printf("\nSchedule saved to 'ipl_schedule.txt'\n");
}

// Function to add days to a date
Date addDays(Date date, int days) {
    struct tm timeinfo = {0};
    time_t rawtime;
   
    timeinfo.tm_year = date.year - 1900;
    timeinfo.tm_mon = date.month - 1;
    timeinfo.tm_mday = date.day;
   
    rawtime = mktime(&timeinfo);
    rawtime += days * 24 * 60 * 60;
   
    timeinfo = *localtime(&rawtime);
   
    Date result;
    result.day = timeinfo.tm_mday;
    result.month = timeinfo.tm_mon + 1;
    result.year = timeinfo.tm_year + 1900;
   
    return result;
}

// Function to compare two dates
int compareDates(Date date1, Date date2) {
    if (date1.year < date2.year) return -1;
    if (date1.year > date2.year) return 1;
    if (date1.month < date2.month) return -1;
    if (date1.month > date2.month) return 1;
    if (date1.day < date2.day) return -1;
    if (date1.day > date2.day) return 1;
    return 0;
}

// Function to check if a date is restricted for a venue
bool isDateRestricted(char venueName[], Date date) {
    int i, j;
   
    for (i = 0; i < numVenues; i++) {
        if (strcmp(venues[i].name, venueName) == 0) {
            for (j = 0; j < venues[i].restrictionCount; j++) {
                if (compareDates(venues[i].restrictionDates[j], date) == 0) {
                    return true;
                }
            }
            break;
        }
    }
   
    return false;
}

// Function to check if a date is a weekend (Saturday or Sunday)
bool isWeekend(Date date) {
    struct tm timeinfo = {0};
    time_t rawtime;
   
    timeinfo.tm_year = date.year - 1900;
    timeinfo.tm_mon = date.month - 1;
    timeinfo.tm_mday = date.day;
   
    rawtime = mktime(&timeinfo);
    timeinfo = *localtime(&rawtime);
   
    return (timeinfo.tm_wday == 0 || timeinfo.tm_wday == 6); // Sunday or Saturday
}

// Function to check if a match can be scheduled between two teams on a given date
bool canScheduleMatch(Team *homeTeam, Team *awayTeam, Date date) {
    // Check if either team has a match on the same day
    if ((homeTeam->lastMatchDate.day == date.day &&
         homeTeam->lastMatchDate.month == date.month &&
         homeTeam->lastMatchDate.year == date.year) ||
        (awayTeam->lastMatchDate.day == date.day &&
         awayTeam->lastMatchDate.month == date.month &&
         awayTeam->lastMatchDate.year == date.year)) {
        return false;
    }
   
    // Check for consecutive matches (no back-to-back days)
    if (homeTeam->lastMatchDate.day != 0) { // If team has played before
        Date nextDay = addDays(homeTeam->lastMatchDate, 1);
        if (compareDates(nextDay, date) == 0) {
            return false;
        }
    }
   
    if (awayTeam->lastMatchDate.day != 0) {
        Date nextDay = addDays(awayTeam->lastMatchDate, 1);
        if (compareDates(nextDay, date) == 0) {
            return false;
        }
    }
   
    // Check for travel time if away team is coming from another venue
    if (awayTeam->lastMatchDate.day != 0) {
        int travelDays = calculateTravelDay(awayTeam->lastMatchVenue, homeTeam->homeVenue);
        Date minTravelDate = addDays(awayTeam->lastMatchDate, travelDays);
       
        if (compareDates(date, minTravelDate) < 0) {
            return false;
        }
    }
   
    // Avoid too many consecutive away games (max 3)
    if (strcmp(awayTeam->lastMatchVenue, awayTeam->homeVenue) != 0 &&
        awayTeam->consecutiveAwayGames >= 3) {
        return false;
    }
   
    return true;
}

// Function to calculate travel days between venues (simplified)
int calculateTravelDay(char fromVenue[], char toVenue[]) {
    // In a real implementation, this would be a lookup table of distances
    // For simplicity, we'll return 1 day if venues are different, 0 if same
    if (strcmp(fromVenue, toVenue) == 0) {
        return 0;
    }
    return 1;
}

// Function to sort teams by points and NRR
void sortTeamsByPoints() {
    int i, j;
    Team temp;
   
    for (i = 0; i < numTeams - 1; i++) {
        for (j = 0; j < numTeams - i - 1; j++) {
            // Sort by points (descending)
            if (teams[j].points < teams[j+1].points) {
                temp = teams[j];
                teams[j] = teams[j+1];
                teams[j+1] = temp;
            }
            // If points are equal, sort by NRR (descending)
            else if (teams[j].points == teams[j+1].points &&
                     teams[j].netRunRate < teams[j+1].netRunRate) {
                temp = teams[j];
                teams[j] = teams[j+1];
                teams[j+1] = temp;
            }
        }
    }
}

// Function to convert a date to a day number for scheduling
int dateToDayNumber(Date date) {
    struct tm timeinfo = {0};
    time_t rawtime;
   
    timeinfo.tm_year = date.year - 1900;
    timeinfo.tm_mon = date.month - 1;
    timeinfo.tm_mday = date.day;
   
    rawtime = mktime(&timeinfo);
   
    // Convert to days since Jan 1, 1970
    return (int)(rawtime / (24 * 60 * 60));
}

// Function to get playoff type name
char* getPlayoffTypeName(int type) {
    switch(type) {
        case 1: return "Qualifier1";
        case 2: return "Eliminator";
        case 3: return "Qualifier2";
        case 4: return "Final";
        default: return "Unknown";
    }
}
