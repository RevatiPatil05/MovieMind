
require('dotenv').config();

const express = require('express');
const cors = require('cors');
const { execFile } = require('child_process');
const fs = require('fs');
const path = require('path');
const util = require('util');

const app = express();
const PORT = 5000;

const execFileAsync = util.promisify(execFile);

const PROJECT_DIR = path.resolve(__dirname, '..');

const ENGINE_PATH = path.join(PROJECT_DIR, 'recommender_omp.exe');
const RATINGS_PATH = path.join(PROJECT_DIR, 'ratings.dat');
const MOVIES_PATH = path.join(PROJECT_DIR, 'movies.dat');

const MAX_USERS = 6040;
const MAX_ITEMS = 3952;

app.use(cors());
app.use(express.json());

// Load movie information from movies.dat
function loadMovies() {
    const content = fs.readFileSync(MOVIES_PATH, 'utf8');
    const movies = {};

    for (const line of content.split(/\r?\n/)) {
        if (!line.trim()) continue;

        const parts = line.split('::');

        if (parts.length >= 3) {
            const movieId = Number(parts[0]);

            movies[movieId] = {
                id: movieId,
                title: parts[1],
                genres: parts.slice(2).join('::')
            };
        }
    }

    return movies;
}

// Find a movie poster using TMDB
async function findMoviePoster(title) {
    try {
        const apiKey = process.env.TMDB_API_KEY;

        if (!apiKey) return null;

        // Remove the year at the end of the title
        const searchTitle = title.replace(/\s*\(\d{4}\)$/, '');

        const url = new URL('https://api.themoviedb.org/3/search/movie');

        url.searchParams.set('api_key', apiKey);
        url.searchParams.set('query', searchTitle);

        const response = await fetch(url);

        if (!response.ok) return null;

        const data = await response.json();

        const movie = data.results?.[0];

        if (!movie || !movie.poster_path) return null;

        return `https://image.tmdb.org/t/p/w500${movie.poster_path}`;

    } catch (error) {
        console.error('TMDB poster error:', error.message);
        return null;
    }
}

// Generate recommendations
app.post('/api/recommend', async (req, res) => {
    let outputPath;

    try {
        const userId = Number(req.body.userId);
        const topN = Number(req.body.topN);
        const threads = Number(req.body.threads);

        if (!Number.isInteger(userId) || userId < 1 || userId > MAX_USERS) {
            return res.status(400).json({
                error: `User ID must be between 1 and ${MAX_USERS}.`
            });
        }

        if (![5, 10].includes(topN)) {
            return res.status(400).json({
                error: 'Choose either 5 or 10 recommendations.'
            });
        }

        if (!Number.isInteger(threads) || threads < 1 || threads > 12) {
            return res.status(400).json({
                error: 'Thread count must be between 1 and 12.'
            });
        }

        if (!fs.existsSync(ENGINE_PATH)) {
            return res.status(500).json({
                error: 'OpenMP executable not found. Build the project first.'
            });
        }

        if (!fs.existsSync(RATINGS_PATH) || !fs.existsSync(MOVIES_PATH)) {
            return res.status(500).json({
                error: 'Dataset files were not found.'
            });
        }

        outputPath = path.join(
            PROJECT_DIR,
            `recommendations_${Date.now()}_${process.pid}.txt`
        );

        await execFileAsync(
            ENGINE_PATH,
            [
                RATINGS_PATH,
                String(MAX_USERS),
                String(MAX_ITEMS),
                String(threads),
                outputPath
            ],
            {
                cwd: PROJECT_DIR,
                windowsHide: true,
                timeout: 120000,
                maxBuffer: 10 * 1024 * 1024
            }
        );

        const output = fs.readFileSync(outputPath, 'utf8');
        const movies = loadMovies();

        const userLine = output
            .split(/\r?\n/)
            .find(line => line.startsWith(`${userId} `) || line === String(userId));

        if (!userLine) {
            return res.status(404).json({
                error: 'No recommendations found for this User ID.'
            });
        }

        const entries = userLine.trim().split(/\s+/).slice(1);

        const recommendations = entries
            .slice(0, topN)
            .map(entry => {
                const [idText, scoreText] = entry.split(':');
                const movieId = Number(idText);
                const movie = movies[movieId];

                if (!movie) return null;

                return {
                    ...movie,
                    score: Number(scoreText)
                };
            })
            .filter(Boolean);

        if (recommendations.length === 0) {
            return res.status(404).json({
                error: 'No unrated movie recommendations are available for this user.'
            });
        }

        // Add poster URLs to the recommendations
        const recommendationsWithPosters = await Promise.all(
            recommendations.map(async movie => ({
                ...movie,
                posterUrl: await findMoviePoster(movie.title)
            }))
        );

        res.json({
            userId,
            threads,
            topN: recommendationsWithPosters.length,
            recommendations: recommendationsWithPosters
        });

    } catch (error) {
        console.error('Recommendation error:', error);

        res.status(500).json({
            error: 'Could not generate recommendations. Check the backend terminal.'
        });

    } finally {
        if (outputPath && fs.existsSync(outputPath)) {
            try {
                fs.unlinkSync(outputPath);
            } catch (error) {
                console.error('Could not delete temporary output:', error.message);
            }
        }
    }
});

app.listen(PORT, () => {
    console.log(`MovieMind backend running at http://localhost:${PORT}`);
});
