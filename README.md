# Lantern

A desktop chat app that runs an AI model on your own computer.
It is free, needs no account, has no usage limits, and keeps every conversation on your machine.

## Inspiration

Using cloud AI models comes with downsides.
Your conversations are sent to and stored on the company's servers.
You can only use the models the company offers, under its rules, and many services add their own filters on top of what the model already refuses.
The free tiers have very low usage limits, and the subscriptions that get past those limits can be too expensive for some people.
Cloud models are the most capable models available, but not everyone needs that much computing power, and not everyone wants to deal with these downsides.
For students, these limits are a real barrier to learning: many can't pay for a subscription, and many don't have reliable internet.

Running a model locally solves the privacy, cost and usage limit problems, and you can choose from thousands of open models, including ones that give you more freedom.
But getting started can be very intimidating.
First you have to install the software that runs a model.
Then you have to research and pick a model that fits your needs, and a size of it that fits your computer's memory.
Then you have to download it and load it, often from a terminal.
Finally, you have to try it to see if it really does what you want, and start over if it doesn't.

Lantern doesn't solve every one of these steps yet, but the idea behind it, and what it already does, are aimed at all of them.
Today it gives you a private, free chat with no usage limits, and it helps you pick a model that fits your computer.

## Project Description

Most AI chat tools run in the cloud.
The free versions limit how much you can use them, and the full versions cost a monthly subscription.
Lantern runs an open-source model locally instead, so anyone with a normal laptop can use an AI assistant as much as they want, for free, and without sending their conversations to a company.
The project fits the BMCC **Accessible Education** theme.
Students can get help with homework, writing and coding from an AI that costs nothing, has no usage limits, and keeps working without internet once the model is downloaded.

What Lantern does:

- **Chat with a local model.** Replies stream in word by word, and a Stop button ends a reply early.
- **Remember conversations.** Every chat is saved in a local SQLite database and listed in a sidebar, so you can reopen an old chat and continue it. The model sees the whole conversation, not just the last message.
- **Help you pick a model.** A short questionnaire asks what you will use Lantern for and whether you want predictable or creative answers. Lantern checks how much memory (RAM) your computer has and recommends a model that fits, plus the temperature (how random the answers are) that suits your answers.

Lantern is the window you chat in.
The model itself runs in [llama.cpp](https://github.com/ggml-org/llama.cpp)'s `llama-server`, which Lantern talks to on `localhost`.

**Built with:** C++23, Qt 6 Widgets (the GUI), Qt SQL with SQLite (saved chats and settings), and llama.cpp.

### C++ concepts

| Concept | Where |
|---|---|
| 2D vectors | `kTemperatures` and `kModels` tables in `app/presets.cpp` |
| Classes | `MainWindow`, `Database`, `Message`, `Sidebar`, `QuestionnaireDialog` |
| Inheritance | `Sidebar`, `QuestionnaireDialog` and `EnterSubmitPlainTextEdit` extend Qt widgets; `DatabaseError` and `HardwareError` extend `std::runtime_error` |
| Aggregation | `MainWindow` uses a `Database` it does not own (`Database &db_`) |
| Pointers | Qt widgets, the in-progress network reply (`curr_res_`) |
| Input validation | Empty prompts can't be sent, Recommend stays disabled until both questions are answered, saved settings are checked before use, models must fit in memory |
| File I/O | SQLite database file; the stylesheet is read with `QFile` |
| Exception handling | `DatabaseError` and `HardwareError` are thrown and caught; `presets::Lookup` throws `std::out_of_range` |
| Templates | `presets::Lookup<T>` reads any 2D table safely |
| New topic | GUI programming with Qt |

## Algorithm

### Recommending a model

1. Read the computer's total RAM from macOS (`sysctlbyname("hw.memsize")`).
2. Allow a model file to use at most **30%** of that RAM.
   A running model needs about 50% more memory than its file size, and the user's other apps need the rest.
3. Put the RAM in a tier: under 16 GB, 16 to 31 GB, or 32 GB and up.
4. Look up the model in a 2D table: the row is the use, the column is the RAM tier.

   | Use | Under 16 GB | 16 to 31 GB | 32 GB and up |
   |---|---|---|---|
   | Homework help | Gemma 3 1B | Gemma 3 4B | Gemma 3 12B |
   | Writing | Gemma 3 1B | Gemma 3 4B | Gemma 3 12B |
   | Coding | Qwen2.5-Coder 1.5B | Qwen2.5-Coder 3B | Qwen2.5-Coder 7B |
   | General questions | Gemma 3 1B | Gemma 3 4B | Gemma 3 12B |

5. If that model is bigger than the 30% limit, fall back to the smallest general model (Gemma 3 1B, 0.81 GB).
   If even that doesn't fit, say the computer doesn't have enough memory.
6. Look up the temperature in a second 2D table (row: use, column: style).

   | Use | Predictable | Creative |
   |---|---|---|
   | Homework help | 0.3 | 0.7 |
   | Writing | 0.7 | 1.0 |
   | Coding | 0.2 | 0.5 |
   | General questions | 0.5 | 0.8 |

7. Show the explanation and the `llama-server` command to run the model, and save the answers so the temperature is used again next time Lantern opens.

### Sending a message

1. If this is a new chat, create it in the database, titled with the first line of the prompt.
2. Save the prompt in the database. If saving fails, show the error and don't send.
3. Build the request from the whole chat history, so the model remembers earlier messages.
   Two user messages in a row (after a failed or stopped reply) are merged into one, because Gemma requires user and assistant turns to alternate.
4. Send it to `llama-server` with streaming on, plus the saved temperature if there is one.
5. As pieces of the reply arrive, split them into `data: ...` events, read the new text from each one, and add it to the screen.
6. When the reply finishes or is stopped, save the text received so far as the assistant's message.

## Challenges

The hardest thing was the lack of time.

I started out building an inference engine from scratch (`engine/`).
That is still the goal, but it had to be postponed.
Before I could write any code, I had to learn how transformers work.
I watched videos about the attention layer and the multilayer perceptron layer, and learned about attention heads, temperature, softmax and more.
Once I started coding, I still had to figure out how to load the model's weights into my code and make my transformer actually work.
An inference engine is hard to build for someone new to them.
On top of that, the AI Innovation Challenge took about 36 hours of my time.

The project requirements were another big challenge.
I spent a lot of time figuring out what I even wanted to make.
When I finally chose the inference engine, there was concern that I couldn't finish it in time, and it didn't clearly fit one of the required UN themes.
That was the biggest reason I switched to the current version of Lantern, which uses llama.cpp's `llama-server` to run the model.
I understand why the requirements exist, but having to fit the project into a theme limited what I could build, and it meant setting aside the project I was most excited about.

Overall, the lack of time and the limited creative freedom are what made this project so difficult.

## Accomplishments

First, I'm proud of my ambition to build an inference engine with so little knowledge of how they work.
An older version of me would never have attempted something like that, and I'm proud of that growth.
It isn't finished, but I'm proud of the progress I made and of what I learned about transformers along the way.

I'm also proud of:

- Building my first fairly complete C++ app.
- Building my first desktop app.
- Using SQLite for the first time. I already knew SQL, but I had never used SQLite, and I'm glad I got to in this project.

Overall, I'm proud of the time I devoted to this project, and I look forward to turning it into what I imagined it could be.

## Future Directions

- **Finish the from-scratch engine** in `engine/` and offer it as a second backend next to `llama-server`.
- **Start the model from inside Lantern**, so users don't have to copy the command into a terminal.
- **Windows and Linux support.** The RAM check only works on macOS today.
- **Manage chats:** rename and delete them, and order the sidebar by last use.
- **Retry button** for a failed or stopped reply.

## Running Lantern

Lantern runs on macOS.
The questionnaire's memory check uses a macOS system call.

### 1. Install the tools

You need Xcode's command line tools (`xcode-select --install`) and [Homebrew](https://brew.sh).

```sh
brew install cmake qt llama.cpp
```

### 2. Build

```sh
git clone https://github.com/mykaelsss/Lantern.git
cd Lantern
cmake -S . -B build
cmake --build build
```

### 3. Start the model

In a separate terminal, start `llama-server` on port 9931.
The first run downloads the model (about 0.8 GB).

```sh
llama-server -hf ggml-org/gemma-3-1b-it-GGUF --port 9931 --no-mmproj
```

Wait until it says the server is listening.
After the first download, add `--offline` to run the model without internet.
To use a different model, click **Help me pick a model** in Lantern and run the command it shows instead.

### 4. Open Lantern

```sh
./build/app
```

Chats are saved in `~/Library/Application Support/Lantern/`.

## Credits

- [Qt 6](https://www.qt.io): the GUI (Qt Widgets), networking (Qt Network) and database access (Qt SQL).
- [SQLite](https://sqlite.org): the database that stores chats and settings, through Qt SQL.
- [llama.cpp](https://github.com/ggml-org/llama.cpp): `llama-server` runs the model.
- [Gemma 3](https://ai.google.dev/gemma) by Google and [Qwen2.5-Coder](https://github.com/QwenLM/Qwen2.5-Coder) by the Qwen team at Alibaba: the recommended models, downloaded as GGUF files from [ggml-org on Hugging Face](https://huggingface.co/ggml-org).
- [llama2.c](https://github.com/karpathy/llama2.c) by Andrej Karpathy: the model and tokenizer file formats my engine reads, the `stories15M` model it was tested with, and a reference I read when I got stuck building the engine.
- [3Blue1Brown's neural network series](https://www.3blue1brown.com/topics/neural-networks): helped me understand how transformers and LLMs work, including attention and the multilayer perceptron layers.
- I used Claude (Anthropic) as a tutor and pair programmer: explaining C++ and Qt, reviewing my code, and helping write some features and this README.
