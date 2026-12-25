# AI prompt log

**AI tool used:** Claude (Anthropic), web chat.
This file lists the prompts the team typed, in order, exactly as written (spelling mistakes kept).
Prompts from any *other* AI conversation (for example the Windows compiler / OpenMP debugging help mentioned in the
report) must be added here by the team: copy them from your chat history.

**How the AI was used:** to suggest datasets and an algorithm, to draft the C code and helper scripts, to explain the
code and prepare viva answers. **What the team did itself:** chose the dataset, compiled and ran everything on Windows
(MSYS2 UCRT64), measured the results, found the checksum mismatch in the first report and corrected it, read and
explained the code, and wrote the report. *(Team: edit the "Verified / changed by us" lines so they are 100% true.)*

---

## Prompt 1 - project definition and dataset choice
> We have a Parallel Programming project with the following problem:
> "Develop a computational solution for generating recommendations from a large user-item interaction dataset. Evaluate its performance as the number of users and items increases."
> Our requirements are:
> * We need a sequential implementation.
> * We need a parallel implementation using OpenMP.
> * We need to compare execution time, speedup, and parallel efficiency.
> * We need to test different numbers of users, items, and threads.
> * We need graphs/tables showing performance.
> * We need to verify that the sequential and parallel versions produce the same results.
> * The project should be simple enough for a BTech student to understand and explain in a viva.
>
> Suggest the BEST publicly available dataset for this project.
> Compare 3-5 suitable datasets and tell me:
> 1. Dataset name 2. What are the users? 3. What are the items? 4. What represents the interaction? 5. Number of users and items 6. Dataset size 7. Whether it is suitable for a recommendation system 8. Whether it is suitable for testing OpenMP performance 9. Whether it is easy to process using C 10. Whether we can create smaller and larger test datasets from it
>
> Finally, select ONE best dataset for our project and explain why it is the best choice.
> Do not suggest a complicated machine-learning/deep-learning solution. We want a simple computational recommendation algorithm suitable for parallel programming.

*AI returned:* comparison of MovieLens 1M/10M/25M, Amazon, Book-Crossing; suggested item-based collaborative filtering with cosine similarity. *Verified / changed by us:* [TEAM: write what you did]

## Prompt 2
> 1 is best
> do according to the first choice to get full marks in our project to MKe best excellent project give the furtther part of our project till the end

*AI returned:* sequential and OpenMP C code, benchmark and plotting scripts. *Verified / changed by us:* [TEAM]

## Prompt 3
> why you not given for C why you gavce for Python

*AI returned:* explanation, plus C versions of the helper tools.

## Prompt 4
> now explain all this what you have given like evry file and every code of that file please because w edont know anythging of this project so please explain in simple but in brief way

*AI returned:* explanation of every file and function.

## Prompt 5
> can we use amazon dataset beacuse that is like we kbow somethinga bout that

*AI returned:* a CSV converter for Amazon data (not used in the final project).

## Prompt 6
> ima sking To you because Sir is going to ask too many questions like why do you use this data set why you have used this nor and what is the approach of solving this like how you have solved how you have taken the help of AI then he is going to ask the programme functions and all that in our C programme so that we have to answer properly in Vaha and tomorrow only we have all these so how can we propagate like Sears point of view is like the your juniors also understand by reading your report only so that is the point of Sir that he has said that make that report in that way so please give me a proper like which data set is more suitable for us also and for teachers also and which will suits to our problem statement also

*AI returned:* final dataset recommendation (MovieLens 1M), viva questions and answers, report outline.

## Prompt 7
> in which file code is tehre

## Prompt 8
> ok now give me what we have used from scratch froms electing dataset also and im not getting that concept of scale users and all tellme everything in the questions answer and alll fomrat that i  should know about our this project

*AI returned:* full question-and-answer guide, including how users and items are scaled.

## Prompt 9
> our teachers said use dataset from kaggle like platform

*AI returned:* Kaggle Anime ratings option and a generic CSV converter (not used in the final project).

## Prompt 10
> we decided to use Movelens 100 k is it good or not

*AI returned:* assessment that 100K is too small for a performance study; later the team chose MovieLens 1M.

## Prompt 11
> ok we will use movielens 1M but in that tharae are these files so which we have to use

*(with a screenshot of the zip contents)* *AI returned:* use `ratings.dat` only.

## Prompt 12
> i have already ubuntu installed on my machine in virtual box so what should i use please giveme stepwise instruction what should i do in next steps ind etail also i wnat to ask that can i run all that on vscode

## Prompt 13
> i have VS code on windows alredy

## Prompt 14
> no i wnat to run on only window vs code is it valid to use or not

*AI returned:* Windows instructions (MSYS2 UCRT64 + VS Code) and Windows-safe code changes.

## Prompt 15
> Continue

## Prompt 16 - viva scripts
> now we are 4 people of our team and wewant scriptwith points to talk on this project our sir is really to crazy while asking questions he asks toomuch so please give us in detail like he asks too much so plese give scripts of 4 peopleso please give all explanations of our projwect expalin codes at last and files also

*(with the report and project zip attached)* *AI returned:* a viva script document; it also pointed out that the report's results did not match `results.csv`.

## Prompt 17 - changes requested after the first viva
> Now you know what happened we have shown just now our project but Sir was very disappointed by us because we have not run any of our simple opening programmers who have not done anything Show now we have to do so many changes in our project and I'm saying now the 1st one is that he says that how your user will come to know that first you are giving the file name while executing we are giving that number of users then number of movies then number of threads like how user came to know that so while running the code income and prompting terminal of his code we should give that enter number of users enter the number of movies enter the ratings like that enter the number of threads not rating like that we should give the in the command prompt while executing our code then he also asked us about that how you checked your answers are correct I am attaching our report that we have shown to our sir Also and then he also give that like said that you have to upload this project on gate like you have to show your contribution on of your four members in the geek project so you should handle you should be able to handle the geet also by doing these projects so you will be able to add this project in your hm also then he also wants the prompt that we have given to our all aliens to do this project then he also ask about like how the number of threads increases like how it will increase the number of threads and all Suhi asked us about like if there are 100 users then can we use the 100 crates and how will be the performance will increase or decrease like as the number of leads increases how the performance will increase and decrease all that he asked us so please give me that properly all these points like how can I do all that I am attaching our report now what are the limitations of our project and he expect it should be sellable like how

*AI returned:* the interactive programs, self-tests, thread-scaling test, GitHub guide, this prompt log and the limitations/scalability document.
